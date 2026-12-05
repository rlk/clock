#include "work.h"

#include <astro.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unit.h>

static int count = 0;  // Display redraw count

static time_t value = 0;      // Current time
static bool   dirty = false;  // Recalculation needed

static calculation prev_rst;  // Previous sunrise or sunset
static calculation next_rst;  // Next sunrise or sunset
static calculation prev_eqs;  // Previous equinox or solstice
static calculation next_eqs;  // Next equinox or solstice
static calculation prev_aps;  // Previous perihelion or aphelion
static calculation next_aps;  // Next perihelion or aphelion

static double location[] = {
    rad(+87.7845),
    rad(+41.8851),
};

static bool set      = false;
static int  adjusted = 0;
static int  selected = 0;

//------------------------------------------------------------------------------

// January 1, 2000 at 12:00:00 PM UTC in seconds since the Unix Epoch.
#define J2000 946728000.0

// Returns the Julian millenium for a time in seconds since the Unix Epoch.
double fromtime(time_t t) {
  return ((double) t - J2000) / 86400.0 / 365250.0;
}

// Returns the time in seconds since the Unix Epoch for a Julian millenium.
time_t totime(double T) {
  return (time_t) ((T * 86400.0 * 365250.0) + J2000);
}

// Returns true if two Julian millenia differ by more than 1 second.
bool toofar(double A, double B) {
  return fabs((B - A) * 86400.0 * 365250.0) > 1.0;
}

// Returns true if two Julian millenia differ by less than 1 second.
bool onesec(double A, double B) {
  return fabs((B - A) * 86400.0 * 365250.0) < 1.0;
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

static void set_value(mutex* m, time_t t) {
  m->enter();
  value = t;
  m->leave();
}

static time_t get_value(mutex* m) {
  m->enter();
  time_t t = value;
  m->leave();
  return t;
}

static void set_dirty(mutex* m) {
  m->enter();
  dirty = true;
  m->leave();
}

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

//------------------------------------------------------------------------------

void clktime(mutex* m, time_t t) {
  set_value(m, t);
}

bool clkwork(mutex* m) {
  if (check(m)) {
    return true;
  } else {
    return step(m);
  }
}

void clkmain(mutex* m, unit buf[ROWS][COLS]) {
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

    unittime(buf[0], totime(calcget(&next_rst, m)));
    unittime(buf[1], get_value(m));
    unittime(buf[2], totime(calcget(&prev_rst, m)));

    buf[ROWS - 1][COLS - 1].dot = count % 2;
  }
}

//------------------------------------------------------------------------------

void clkswitch(mutex* m, bool b) {
  set = b;
  set_dirty(m);
}

void clkselect(mutex* m, int d) {
  selected += d;
  set_dirty(m);
}

void clkadjust(mutex* m, int d) {
  adjusted += d;
  set_value(m, add_mday(get_value(m), d));
  set_dirty(m);
}
