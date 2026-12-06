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

static int count = 0;  // Display redraw count

static bool   m_dirty    = false;
static time_t m_current  = 0;
static time_t m_noon_xit = 0;
static time_t m_next_rst = 0;
static time_t m_prev_rst = 0;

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

// Returns true if two Julian millenia differ by less than 1 second.
// bool onesec(double A, double B) {
//   return fabs((B - A) * 86400.0 * 365250.0) < 1.0;
// }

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
/*
static void rst_update(mutex* m, double T) {
  const double o = 12.0 / 365250.0 / 24.0;

  calculation c;

  if (calcinit(&c, m, rst, location, T, T + RST_D) < 0) {
    calccopy(&prev_rst, m, &c);
    calcinit(&next_rst, m, rst, location, T + o, T + o + RST_D);
  } else {
    calccopy(&next_rst, m, &c);
    calcinit(&prev_rst, m, rst, location, T - o, T - o + RST_D);
  }
}
*/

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
/*
static bool check(mutex* m) {
  m->enter();
  bool   d = dirty;
  time_t t = value;
  dirty    = false;
  m->leave();

  if (d) {
    const double T = fromtime(t);
    rst_update(m, T);
    return true;
  }
  return false;
}

static bool step(mutex* m) {
  static int i = 0;

  for (int c = 0; c < 2; c++) {
    i = (i + 1) % 2;

    if (i == 0 && calctest(&prev_rst, m, toofar)) {
      calcstep(&prev_rst, m, rst, location);
      return true;
    }
    if (i == 1 && calctest(&next_rst, m, toofar)) {
      calcstep(&next_rst, m, rst, location);
      return true;
    }
  }
  return false;
}
*/
//------------------------------------------------------------------------------

static calculation curr_rst;  // Current solar altitude
static calculation noon_xit;  // Nearest meridian transit
static calculation noon_alt;  // Altitude at nearest meridian transit
static calculation next_rst;  // Next sunrise or sunset
static calculation prev_rst;  // Previous sunrise or sunset
static calculation next_eqs;  // Next equinox or solstice
static calculation prev_eqs;  // Previous equinox or solstice
static calculation next_aps;  // Next perihelion or aphelion
static calculation prev_aps;  // Previous perihelion or aphelion

// Provides noon_xit.
static void calc_noon_xit(double T) {
  const double d = location[0] / 2.0 / M_PI;
  const double a = T * 365250.0;
  const double b = round(a + d);
  const double U = b / 365250.0;

  calc_init(&noon_xit, lha, location, U - 0.5 * HOURS, U + 0.5 * HOURS);
  while (calc_test(&noon_xit, toofar)) calc_step(&noon_xit, lha, location);
}

// Provides curr_rst.
static void calc_curr_rst(double T) {
  calc_init(&curr_rst, rst, location, T, T);
}

// Provides noon_alt.
// Requires noon_xit.
static void calc_noon_alt() {
  calc_init(&noon_alt, rst, location, noon_xit.x0, noon_xit.x0);
}

// Provides next_rst and prev_rst.
// Requires noon_alt and curr_rst.
static void calc_rst() {
  const double T0 = noon_alt.x0;  // median transit time
  const double h0 = noon_alt.y0;  // median transit solar altitude
  const double T1 = curr_rst.x0;  // current time
  const double h1 = curr_rst.y0;  // current solar altitude

  // if the sun rises today
  if (h0 > 0) {
    // If the sun is up
    if (h1 > 0) {
      calc_init(&prev_rst, rst, location, T0 - 0.5 * DAYS, T0);
      calc_init(&next_rst, rst, location, T0, T0 + 0.5 * DAYS);
    }

    // else if the sun is down and it's before noon
    else if (T1 < T0) {
      calc_init(&prev_rst, rst, location, T0 - DAYS, T0 - 0.5 * DAYS);
      calc_init(&next_rst, rst, location, T0 - 0.5 * DAYS, T0);
    }

    // else if the sun is down and it's after noon
    else {
      calc_init(&prev_rst, rst, location, T0, T0 + 0.5 * DAYS);
      calc_init(&next_rst, rst, location, T0 + 0.5 * DAYS, T0 + DAYS);
    }

    while (calc_test(&prev_rst, toofar)) calc_step(&prev_rst, rst, location);
    while (calc_test(&next_rst, toofar)) calc_step(&next_rst, rst, location);

  } else {
    memset(&next_rst, 0, sizeof(calculation));
    memset(&prev_rst, 0, sizeof(calculation));
  }
}

void go(mutex* m) {
  const double T = fromtime(get_current(m));

  calc_noon_xit(T);
  calc_noon_alt();
  calc_curr_rst(T);

  calc_rst();

  m->enter();
  m_noon_xit = totime(noon_xit.x0);
  m_next_rst = totime(next_rst.x0);
  m_prev_rst = totime(prev_rst.x0);
  m->leave();
}

/* while some state is not met */
/*     keep looping */
/*     don't assume we're doing a task start-to-finish */
/*     and don't assume the inputs are constant through the run */

//------------------------------------------------------------------------------

/*

Consider flushing the read FIFO when work is complete
  This will eliminate redundant updates

Also maybe flush on startup

Ensure the main thread doesn't block on a full FIFO.

*/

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
    const time_t next_rst = m_next_rst;
    const time_t current  = m_current;
    const time_t prev_rst = m_prev_rst;
    m->leave();

    unittime(buf[0], next_rst);
    unittime(buf[1], current);
    unittime(buf[2], prev_rst);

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
