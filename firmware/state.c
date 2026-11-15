#include "state.h"

#include <astro.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>

static int    count   = 0;  // Display updates
static time_t current = 0;  // Current time
static bool   dirty   = false;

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

enum item {
  IT_SEC = 0,
  IT_MIN,
  IT_HOUR,
  IT_MDAY,
  IT_MON,
  IT_YEAR,
  IT_WDAY,
};

static bool set   = false;
static int  index = 0;
static int  value = 0;

static const char monstr[12][4] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
};

static const char daystr[7][4] = {
    "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT",
};

//------------------------------------------------------------------------------

// Returns the Julian millenium for a time in seconds since the Unix Epoch.
static double fromtime(time_t t) {
  return ((double) t - 946728000.0) / 86400.0 / 365250.0;
}

// Returns the time in seconds since the Unix Epoch for a Julian millenium.
static time_t totime(double T) {
  return (time_t) ((T * 86400.0 * 365250.0) + 946728000.0);
}

// Returns true if two Julian millenia differ by more than 1 second.
static int toofar(double T0, double T1) {
  return (T1 - T0) * 86400.0 * 365250.0 > 1.0;
}

//------------------------------------------------------------------------------

int get_mday(time_t t) {
  struct tm tm;

  localtime_r(&t, &tm);

  return tm.tm_mday;
}

time_t set_mday(time_t t, int mday) {
  struct tm      tm;
  struct timeval tv;

  localtime_r(&t, &tm);

  tm.tm_mday = mday;
  tv.tv_sec  = mktime(&tm);
  tv.tv_usec = 0;

  settimeofday(&tv, NULL);

  return tv.tv_sec;
}

//------------------------------------------------------------------------------

void rst_update(double T) {
  const double o = 1.0 / 365250.0 / 2.0;

  calculation c;

  c.enter = prev_rst.enter;
  c.leave = prev_rst.leave;

  if (calcinit(&c, rst, location, T, T + RST_D) > 0) {
    calccopy(&next_rst, &c);
    calcinit(&prev_rst, rst, location, T - o, T - o + RST_D);
  } else {
    calccopy(&prev_rst, &c);
    calcinit(&next_rst, rst, location, T + o, T + o + RST_D);
  }
}

void work_check() {
  prev_rst.enter();
  bool d = dirty;
  dirty  = false;
  prev_rst.leave();

  if (d) rst_update(fromtime(current));
}

void work_step() {
  static int i = 0;

  if (i == 0 && calctest(&prev_rst, toofar)) calcstep(&prev_rst, rst, location);
  if (i == 1 && calctest(&next_rst, toofar)) calcstep(&next_rst, rst, location);

  i = (i + 1) % 2;
}

//------------------------------------------------------------------------------

static void put(state* s, char c) {
  switch (c) {
    case '0':
      s->digit = 'O';
      break;
    case '5':
      s->digit = 'S';
      break;
    default:
      s->digit = c;
      break;
  }
}

void state_clear(state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

void state_digits(state* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].digit;
  }
  str[c] = '\0';
}

void state_dots(state* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].dot ? '.' : ' ';
  }
  str[c] = '\0';
}

void state_dec(state* buf, int d, int n) {
  for (int i = 0; i < n; i++, d /= 10) {
    put(buf + n - i - 1, '0' + d % 10);
  }
}

void state_str(state* buf, const char* str) {
  for (int i = 0; str[i]; i++) {
    put(buf + i, str[i]);
  }
}

void state_time(state* buf, time_t time) {
  struct tm tm;

  localtime_r(&time, &tm);

  tm.tm_year += 1900;

  state_str(buf + 0, daystr[tm.tm_wday]);
  state_str(buf + 4, monstr[tm.tm_mon]);
  state_dec(buf + 8, tm.tm_mday, 2);
  state_dec(buf + 11, tm.tm_year, 4);
  state_dec(buf + 16, tm.tm_hour, 2);
  state_dec(buf + 19, tm.tm_min, 2);
  state_dec(buf + 22, tm.tm_sec, 2);
  state_str(buf + 25, tzname[tm.tm_isdst]);
}

void state_bin(state* buf, uint32_t x) {
  const int n = 32;
  for (int i = 0; i < n; i++) {
    buf[n - i - 1].dot = x & 1;
    x >>= 1;
  }
}

void state_main(state buf[ROWS][COLS], time_t t) {
  current = t;
  count++;

  if (set) {
    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot       = (index == c) ? 1 : 0;
        buf[r][c].digit     = 'O';
        buf[r][c].intensity = (value == c) ? 9 : 0;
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

    state_time(buf[0], totime(calcget(&next_rst)));
    state_time(buf[1], current);
    state_time(buf[2], totime(calcget(&prev_rst)));

    // state_bin(buf[1], (uint32_t) current);
    // state_bin(buf[2], (uint32_t) count);

    buf[ROWS - 1][COLS - 1].dot = count % 2;
  }
}

void state_work() {
  work_check();
  work_step();
}

void state_init(procedure enter, procedure leave) {
  prev_rst.enter = enter;
  prev_rst.leave = leave;
  next_rst.enter = enter;
  next_rst.leave = leave;
  prev_eqs.enter = enter;
  prev_eqs.leave = leave;
  next_eqs.enter = enter;
  next_eqs.leave = leave;
  prev_aps.enter = enter;
  prev_aps.leave = leave;
  next_aps.enter = enter;
  next_aps.leave = leave;
}

//------------------------------------------------------------------------------

void switched(bool b) {
  set = b;
}

void selected(int d) {
  value += d;
}

void adjusted(int d) {
  index += d;
  set_mday(current, get_mday(current) + d);

  prev_rst.enter();
  dirty = true;
  prev_rst.leave();
}
