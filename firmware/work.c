#include "work.h"

#include <astro.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unit.h>

//------------------------------------------------------------------------------

// These values are shared between the MAIN and WORK threads.

static bool   m_dirty        = false;
static time_t m_current      = 0;
static time_t m_transit      = 0;
static time_t m_next_horizon = 0;
static time_t m_prev_horizon = 0;

static double location[] = {
    rad(+87.7845),
    rad(+41.8851),
};

static bool set      = false;
static int  adjusted = 0;
static int  selected = 0;

//------------------------------------------------------------------------------

// January 1, 2000, 12:00:00 PM UTC in seconds since the Unix Epoch.
#define J2000 946728000.0

// Returns the Julian millenium for a time in seconds since the Unix Epoch.
double fromtime(time_t t) {
  return ((double) t - J2000) / 86400.0 / 365250.0;
}

// Returns the time in seconds since the Unix Epoch for a Julian millenium.
time_t totime(double T) {
  return (time_t) ((T * 86400.0 * 365250.0) + J2000);
}

// Returns true if two Julian millenia differ by more than the limit.
bool toofar(double A, double B) {
  return fabs((B - A) * 86400.0 * 365250.0) > 0.25;
  // return fabs((B - A) * 86400.0 * 365250.0) > 1.0;
}

//------------------------------------------------------------------------------

// Get a time value's day-of-the-month.
static int get_mday(time_t t) {
  struct tm tm;

  localtime_r(&t, &tm);

  return tm.tm_mday;
}

// Set a time value's day-of-the-month.
static time_t set_mday(time_t t, int mday) {
  struct tm      tm;
  struct timeval tv;

  localtime_r(&t, &tm);

  tm.tm_mday = mday;
  tv.tv_sec  = mktime(&tm);
  tv.tv_usec = 0;

  settimeofday(&tv, NULL);

  return tv.tv_sec;
}

// Add to a time value's day-of-the-month.
static time_t add_mday(time_t t, int d) {
  return set_mday(t, get_mday(t) + d);
}

//------------------------------------------------------------------------------

static void set_current(mutex* m, time_t t) {
  m->enter();
  m_current = t;
  m->leave();
}

static time_t get_current(mutex* m) {
  m->enter();
  time_t t = m_current;
  m->leave();
  return t;
}

static void set_dirty(mutex* m) {
  m->enter();
  m_dirty = true;
  m->leave();
}

//------------------------------------------------------------------------------

// These values are local to the WORK thread.

static double current_alt;  // Current solar altitude
static double transit_alt;  // Nearest meridian transit altitude
static double transit_T;    // Nearest meridian transity time

static calculation transit;       // Nearest meridian transit
static calculation next_horizon;  // Next sunrise or sunset
static calculation prev_horizon;  // Previous sunrise or sunset
static calculation next_colure;   // Next equinox or solstice
static calculation prev_colure;   // Previous equinox or solstice
static calculation next_apsis;    // Next perihelion or aphelion
static calculation prev_apsis;    // Previous perihelion or aphelion

static const char* next_horizon_str;  // Next sunrise or sunset string
static const char* prev_horizon_str;  // Previous sunrise or sunset string
static const char* next_colure_str;   // Next equinox or solstice string
static const char* prev_colure_str;   // Previous equinox or solstice string
static const char* next_apsis_str;    // Next perihelion or aphelion string
static const char* prev_apsis_str;    // Previous perihelion or aphelion string

static int count = 0;  // Display redraw count

//------------------------------------------------------------------------------

// Provides current_alt.
static void calc_current(double T) {
  current_alt = alt(T, location);
}

// Provides transit, transit_T, and transit_alt.
static void calc_transit(double T) {
  const double d = location[0] / 2.0 / M_PI;

  const double J = T * 365250.0;
  const double M = round(J - d);
  const double U = M / 365250.0;

  calc_init(&transit, ang, location, U - 0.5 * HOURS, U + 0.5 * HOURS);
  while (calc_test(&transit, toofar)) calc_step(&transit, ang, location);

  transit_T   = calc_value(&transit);
  transit_alt = alt(transit_T, location);
}

// Provides next_horizon and prev_horizon.
static void calc_horizon(double T) {
  // if the sun rises today
  if (transit_alt > 0) {
    const double T0 = transit_T;

    // If the sun is up
    if (current_alt > 0) {
      calc_init(&prev_horizon, alt, location, T0 - 0.5 * DAYS, T0 - 0.0 * DAYS);
      calc_init(&next_horizon, alt, location, T0 - 0.0 * DAYS, T0 + 0.5 * DAYS);
    }

    // else if the sun is down and it's before noon
    else if (T < T0) {
      calc_init(&prev_horizon, alt, location, T0 - 1.0 * DAYS, T0 - 0.5 * DAYS);
      calc_init(&next_horizon, alt, location, T0 - 0.5 * DAYS, T0 + 0.0 * DAYS);
    }

    // else if the sun is down and it's after noon
    else {
      calc_init(&prev_horizon, alt, location, T0 - 0.0 * DAYS, T0 + 0.5 * DAYS);
      calc_init(&next_horizon, alt, location, T0 + 0.5 * DAYS, T0 + 1.0 * DAYS);
    }

    while (calc_test(&prev_horizon, toofar))
      calc_step(&prev_horizon, alt, location);
    while (calc_test(&next_horizon, toofar))
      calc_step(&next_horizon, alt, location);

  } else {
    memset(&next_horizon, 0, sizeof(calculation));
    memset(&prev_horizon, 0, sizeof(calculation));
  }
}

void go(mutex* m) {
  const double T = fromtime(get_current(m));

  calc_current(T);
  calc_transit(T);
  calc_horizon(T);

  m->enter();
  m_transit      = totime(transit.x0);
  m_next_horizon = totime(next_horizon.x0);
  m_prev_horizon = totime(prev_horizon.x0);
  m->leave();
}

/* while some state is not met */
/*     keep looping */
/*     don't assume we're doing a task start-to-finish */
/*     and don't assume the inputs are constant through the run */

//------------------------------------------------------------------------------

void clk_time(mutex* m, time_t t) {
  set_current(m, t);
}

void clk_work(mutex* m, uint32_t unused) {
  go(m);
}

void clk_main(mutex* m, unit buf[ROWS][COLS]) {
  count++;

  if (set) {
    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot       = (adjusted == c) ? 1 : 0;
        buf[r][c].digit     = 'O';
        buf[r][c].intensity = (selected == c) ? 9 : 0;
      }
    }
  } else {
    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot       = 0;
        buf[r][c].digit     = ' ';
        buf[r][c].intensity = 3;
      }
    }

    m->enter();
    const time_t next_horizon = m_next_horizon;
    const time_t current      = m_current;
    const time_t prev_horizon = m_prev_horizon;
    m->leave();

    unittime(buf[0], next_horizon);
    unittime(buf[1], current);
    unittime(buf[2], prev_horizon);

    buf[ROWS - 1][COLS - 1].dot = count % 2;
  }
}

//------------------------------------------------------------------------------

void clk_switch(mutex* m, bool b) {
  set = b;
  set_dirty(m);
}

void clk_select(mutex* m, int d) {
  selected += d;
  set_dirty(m);
}

void clk_adjust(mutex* m, int d) {
  adjusted += d;
  set_current(m, add_mday(get_current(m), d));
  set_dirty(m);
}
