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

static void nothing() {
}

static bool never() {
  return false;
}

static void (*enter)() = nothing;
static void (*leave)() = nothing;
static bool (*yield)() = never;

//------------------------------------------------------------------------------

// These values are shared between the MAIN and WORK threads.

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

static void set_current(time_t t) {
  enter();
  m_current = t;
  leave();
}

static time_t get_current() {
  time_t t;
  enter();
  t = m_current;
  leave();
  return t;
}

//------------------------------------------------------------------------------

// These values are local to the WORK thread.

static double current_h;  // Current solar altitude
static double transit_h;  // Nearest solar noon altitude
static double transit_T;  // Nearest solar noon time

static double next_transit_T;  // Next solar noon or midnight
static double prev_transit_T;  // Previous solar noon or midnight
static double next_horizon_T;  // Next sunrise or sunset
static double prev_horizon_T;  // Previous sunrise or sunset
static double next_season_T;   // Next equinox or solstice
static double prev_season_T;   // Previous equinox or solstice

static calculation transit;       // Nearest solar noon calculation
static calculation next_horizon;  // Next sunrise or sunset calculation
static calculation prev_horizon;  // Previous sunrise or sunset calculation
static calculation next_season;   // Next equinox or solstice calculation
static calculation prev_season;   // Previous equinox or solstice calculation

static const char* next_horizon_str;  // Next sunrise or sunset string
static const char* prev_horizon_str;  // Previous sunrise or sunset string
static const char* next_season_str;   // Next equinox or solstice string
static const char* prev_season_str;   // Previous equinox or solstice string

static double last_T = 0;  // Time of last complete update

static int count = 0;  // Display redraw count

//------------------------------------------------------------------------------

static bool check() {
  const double t_transit      = totime(calc_value(&transit));
  const double t_next_horizon = totime(calc_value(&next_horizon));
  const double t_prev_horizon = totime(calc_value(&prev_horizon));

  enter();
  m_transit      = t_transit;
  m_next_horizon = t_next_horizon;
  m_prev_horizon = t_prev_horizon;
  leave();

  return yield();
}

static bool calc_current(double T) {
  current_h = alt(T, location);
  return false;
}

static bool calc_transit(double T) {
  const double d = location[0] / 2.0 / M_PI;
  const double J = T * 365250.0;
  const double M = round(J - d) + d;
  const double U = M / 365250.0;

  calc_init(&transit, ang, location, U - 0.5 * HOURS, U + 0.5 * HOURS);
  if (check()) return true;

  while (calc_test(&transit, toofar)) {
    calc_step(&transit, ang, location);
    if (check()) return true;
  }

  transit_T = calc_value(&transit);
  transit_h = alt(transit_T, location);  // TODO: optimize

  if (T < transit_T) {
    prev_transit_T = transit_T - 0.5 * DAYS;
    next_transit_T = transit_T;
  } else {
    prev_transit_T = transit_T;
    next_transit_T = transit_T + 0.5 * DAYS;
  }
  return false;
}

static bool calc_horizon(double T) {
  // if the sun rises today
  if (transit_h > 0) {
    const double T0 = transit_T;

    // If the sun is up
    if (current_h > 0) {
      calc_init(&prev_horizon, alt, location, T0 - 0.5 * DAYS, T0 - 0.0 * DAYS);
      if (check()) return true;
      calc_init(&next_horizon, alt, location, T0 - 0.0 * DAYS, T0 + 0.5 * DAYS);
      if (check()) return true;
    }

    // else if the sun is down and it's before noon
    else if (T < T0) {
      calc_init(&prev_horizon, alt, location, T0 - 1.0 * DAYS, T0 - 0.5 * DAYS);
      if (check()) return true;
      calc_init(&next_horizon, alt, location, T0 - 0.5 * DAYS, T0 + 0.0 * DAYS);
      if (check()) return true;
    }

    // else if the sun is down and it's after noon
    else {
      calc_init(&prev_horizon, alt, location, T0 - 0.0 * DAYS, T0 + 0.5 * DAYS);
      if (check()) return true;
      calc_init(&next_horizon, alt, location, T0 + 0.5 * DAYS, T0 + 1.0 * DAYS);
      if (check()) return true;
    }

    while (calc_test(&prev_horizon, toofar)) {
      calc_step(&prev_horizon, alt, location);
      if (check()) return true;
    }
    while (calc_test(&next_horizon, toofar)) {
      calc_step(&next_horizon, alt, location);
      if (check()) return true;
    }

  } else {
    memset(&next_horizon, 0, sizeof(calculation));
    memset(&prev_horizon, 0, sizeof(calculation));
  }

  prev_horizon_T = calc_value(&prev_horizon);
  next_horizon_T = calc_value(&next_horizon);

  return false;
}

bool go() {
  const double T = fromtime(get_current());

  if (last_T != T) {
    if (T < prev_transit_T || next_transit_T <= T) {
      if (calc_current(T)) return true;
      if (calc_transit(T)) return true;
    }
    if (T < prev_horizon_T || next_horizon_T <= T) {
      if (calc_horizon(T)) return true;
    }
    last_T = T;
  }

  return false;
}

//------------------------------------------------------------------------------

void clk_init(void (*e)(), void (*l)(), bool (*y)()) {
  enter          = e ? e : nothing;
  leave          = l ? l : nothing;
  yield          = y ? y : never;
  last_T         = 0;
  next_transit_T = 0;
  prev_transit_T = 0;
  next_horizon_T = 0;
  prev_horizon_T = 0;
  next_season_T  = 0;
  prev_season_T  = 0;
}

void clk_time(time_t t) {
  set_current(t);
}

void clk_work() {
  go();
}

void clk_main(unit buf[ROWS][COLS]) {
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

    enter();
    const time_t next_horizon = m_next_horizon;
    const time_t current      = m_current;
    const time_t prev_horizon = m_prev_horizon;
    leave();

    unittime(buf[0], next_horizon);
    unittime(buf[1], current);
    unittime(buf[2], prev_horizon);

    buf[1][23].dot = count % 2;
  }
}

//------------------------------------------------------------------------------

void clk_switch(bool b) {
  set = b;
}

void clk_select(int d) {
  selected += d;
}

void clk_adjust(int d) {
  adjusted += d;
}
