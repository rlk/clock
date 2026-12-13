#include "work.h"

#include <astro.h>
#include <math.h>
#include <set.h>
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

static bool   m_working     = false;
static time_t m_current      = 0;
static time_t m_transit      = 0;
static time_t m_next_horizon = 0;
static time_t m_prev_horizon = 0;
static time_t m_next_season  = 0;
static time_t m_prev_season  = 0;

//------------------------------------------------------------------------------

static double location[] = {
    rad(+87.7845),
    rad(+41.8851),
};

static bool set         = false;
static int  select_page = 0;
static int  select_item = 0;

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
}

//------------------------------------------------------------------------------

static void set_working(bool b) {
  enter();
  m_working = b;
  leave();
}

static void set_current(time_t t) {
  enter();
  m_current = t;
  leave();
}

bool clk_working() {
  bool b;
  enter();
  b = m_working;
  leave();
  return b;
}

time_t clk_current() {
  time_t t;
  enter();
  t = m_current;
  leave();
  return t;
}

//------------------------------------------------------------------------------

static const char* s_empty    = "";
static const char* s_sunrise  = "Sunrise";
static const char* s_sunset   = " Sunset";
static const char* s_equinox  = "Equinox";
static const char* s_solstice = "Solstce";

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

static const char* s_next_horizon = "";  // Next sunrise or sunset string
static const char* s_prev_horizon = "";  // Previous sunrise or sunset string
static const char* s_next_season  = "";  // Next equinox or solstice string
static const char* s_prev_season  = "";  // Previous equinox or solstice string

static double last_T = 0;  // Time of last complete update

static int count = 0;  // Display redraw count

//------------------------------------------------------------------------------

// The op functions perform astronomical calculations in a background thread
// running on Core 1. They use a form of cooperative multitasking.
//
// The configured yield function indicates a request to switch tasks. Each op
// function checks the value frequently, returning true if a yield request is
// detected, or false if the calculation completed normally.
//
// Additionally, with each yield check, the current state of all calculations is
// synchronized to shared memory, protected by the configured enter and leave
// functions. This permits a live view of the calculations as they progress.

// Post current results. Return true on yield.
static bool op_yield() {
  const double t_transit      = totime(calc_value(&transit));
  const double t_next_horizon = totime(calc_value(&next_horizon));
  const double t_prev_horizon = totime(calc_value(&prev_horizon));
  const double t_next_season  = totime(calc_value(&next_season));
  const double t_prev_season  = totime(calc_value(&prev_season));

  enter();
  m_transit      = t_transit;
  m_next_horizon = t_next_horizon;
  m_prev_horizon = t_prev_horizon;
  m_next_season  = t_next_season;
  m_prev_season  = t_prev_season;
  leave();

  return yield();
}

// Run a full calculation. Return true on earliest yield.
static bool op_calc(calculation* c, function f, double x0, double x1) {
  calc_init(c, f, location, x0, x1);
  if (op_yield()) return true;

  while (calc_test(c, toofar)) {
    calc_step(c, f, location);
    if (op_yield()) return true;
  }
  return false;
}

// Calculate the nearest time of solar transit (and bracketing midnight).
static bool op_transit(double T) {
  const double d = location[0] / 2.0 / M_PI;
  const double J = T * 365250.0;
  const double M = round(J - d) + d;
  const double U = M / 365250.0;

  if (op_calc(&transit, ang, U - 30 * MINUTES, U + 30 * MINUTES)) return true;

  transit_T = calc_value(&transit);

  if (T < transit_T) {
    prev_transit_T = transit_T - 12 * HOURS;
    next_transit_T = transit_T;
  } else {
    prev_transit_T = transit_T;
    next_transit_T = transit_T + 12 * HOURS;
  }
  return false;
}

// Calculate the solar altitude at the current and transit times.
static bool op_altitude(double current_T) {
  current_h = alt(current_T, location);
  transit_h = alt(transit_T, location);
  return op_yield();
}

// Calculate the nearest sunrise and sunset.
static bool op_horizon(double T) {
  // if the sun rises today
  if (transit_h > 0) {
    const double tm24 = transit_T - 24 * HOURS;
    const double tm12 = transit_T - 12 * HOURS;
    const double noon = transit_T;
    const double tp12 = transit_T + 12 * HOURS;
    const double tp24 = transit_T + 24 * HOURS;

    // If the sun is up
    if (current_h > 0) {
      s_prev_horizon = s_sunrise;
      s_next_horizon = s_sunset;
      if (op_calc(&prev_horizon, alt, tm12, noon)) return true;
      if (op_calc(&next_horizon, alt, noon, tp12)) return true;
    }

    // else if the sun is down and it's before noon
    else if (T < noon) {
      s_prev_horizon = s_sunset;
      s_next_horizon = s_sunrise;
      if (op_calc(&prev_horizon, alt, tm24, tm12)) return true;
      if (op_calc(&next_horizon, alt, tm12, noon)) return true;
    }

    // else if the sun is down and it's after noon
    else {
      s_prev_horizon = s_sunset;
      s_next_horizon = s_sunrise;
      if (op_calc(&prev_horizon, alt, noon, tp12)) return true;
      if (op_calc(&next_horizon, alt, tp12, tp24)) return true;
    }

  } else {
    s_prev_horizon = s_empty;
    s_next_horizon = s_empty;
    memset(&next_horizon, 0, sizeof(calculation));
    memset(&prev_horizon, 0, sizeof(calculation));
  }

  prev_horizon_T = calc_value(&prev_horizon);
  next_horizon_T = calc_value(&next_horizon);

  return false;
}

// Calculate the nearest solstice and equinox.
static bool op_season(double T) {
  const double lambda = mar(T, 0);
  const double d      = 0.25 * YEARS;

  if (lambda < -M_PI_2) {
    // Fall
    s_prev_season = s_equinox;
    s_next_season = s_solstice;
    if (op_calc(&prev_season, sep, T - d, T)) return true;
    if (op_calc(&next_season, dec, T, T + d)) return true;
  } else if (lambda < 0.0) {
    // Winter
    s_prev_season = s_solstice;
    s_next_season = s_equinox;
    if (op_calc(&prev_season, dec, T - d, T)) return true;
    if (op_calc(&next_season, mar, T, T + d)) return true;
  } else if (lambda < +M_PI_2) {
    // Spring
    s_prev_season = s_equinox;
    s_next_season = s_solstice;
    if (op_calc(&prev_season, mar, T - d, T)) return true;
    if (op_calc(&next_season, jun, T, T + d)) return true;
  } else {
    // Summer
    s_prev_season = s_solstice;
    s_next_season = s_equinox;
    if (op_calc(&prev_season, jun, T - d, T)) return true;
    if (op_calc(&next_season, sep, T, T + d)) return true;
  }

  prev_season_T = calc_value(&prev_season);
  next_season_T = calc_value(&next_season);

  return false;
}

// Refresh all values. Return true if yield interrupts any calculation.
bool go() {
  const double T = fromtime(clk_current());

  if (T < prev_transit_T || next_transit_T <= T) {
    if (op_transit(T)) return true;
  }
  if (T < prev_horizon_T || next_horizon_T <= T) {
    if (op_altitude(T)) return true;
    if (op_horizon(T)) return true;
  }
  if (T < prev_season_T || next_season_T <= T) {
    if (op_season(T)) return true;
  }

  return false;
}

//------------------------------------------------------------------------------

static void display_clr(unit buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

static void display_ext(unit buf[ROWS][COLS]) {
  const char* s_next = s_empty;
  const char* s_prev = s_empty;
  time_t      t_next;
  time_t      t_prev;

  enter();
  switch (select_page % 2) {
    case 0:
      t_next = m_next_horizon;
      t_prev = m_prev_horizon;
      s_next = s_next_horizon;
      s_prev = s_prev_horizon;
      break;
    case 1:
      t_next = m_next_season;
      t_prev = m_prev_season;
      s_next = s_next_season;
      s_prev = s_prev_season;
      break;
  }
  leave();

  unittime(buf[0], t_next, s_next);
  unittime(buf[2], t_prev, s_prev);
}

static void display_now(unit buf[ROWS][COLS]) {
  unittime(buf[1], clk_current(), s_empty);
}

static void display_set(unit buf[ROWS][COLS]) {
  display_clr(buf);
  display_ext(buf);
  display_now(buf);

  for (int c = 0; c < COLS; c++) {
    buf[1][c].intensity = 1;
  }
  unititem(buf[1], select_item, 15);
}

static void display_run(unit buf[ROWS][COLS]) {
  display_clr(buf);
  display_ext(buf);
  display_now(buf);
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

bool clk_work() {
  set_working(true);
  bool yielded = go();
  set_working(false);
  return yielded;
}

void clk_main(unit buf[ROWS][COLS]) {
  if (set) {
    display_set(buf);
  } else {
    display_run(buf);
  }
  buf[ROWS - 1][COLS - 1].dot = (count++) % 2;
}

void clk_switch(bool b) {
  set = b;
}

void clk_select(int d) {
  const int c = T_COUNT;
  if (set) {
    select_item = (((select_item + d) % c) + c) % c;
  } else {
    select_page = (((select_page + d) % 2) + 2) % 2;
  }
}

void clk_adjust(int d) {
  if (set) {
    set_add(select_item, d);
    last_T = 0;
  }
}
