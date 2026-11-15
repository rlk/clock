#include "state.h"

#include <astro.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

static int    count   = 0;  // Display updates
static time_t current = 0;  // Current time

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

static int it_sec;
static int it_min;
static int it_hour;
static int it_mday;
static int it_mon;
static int it_year;
static int it_wday;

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

void state_check() {
  const double T = fromtime(current);
  calculation  c;

  // If the current time falls outside the sunrise / sunset range, recalculate.
  if (T < prev_rst.x0 || next_rst.x0 < T) {
    const double o = 1.0 / 365250.0 / 2.0;

    rst_init(&c, location, T);

    if (c.y0 < c.y1) {
      next_rst = c;
      rst_init(&prev_rst, location, T - o);
    } else {
      prev_rst = c;
      rst_init(&next_rst, location, T + o);
    }
  }
}

void state_step() {
  static int i = 0;

  if (i == 0 && rst_test(&prev_rst, toofar)) rst_step(&prev_rst, location);
  if (i == 1 && rst_test(&next_rst, toofar)) rst_step(&next_rst, location);

  i = (i + 1) % 2;
}

//------------------------------------------------------------------------------

static void put(struct state* s, char c) {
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

void state_clear(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

void state_digits(struct state* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].digit;
  }
  str[c] = '\0';
}

void state_dots(struct state* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].dot ? '.' : ' ';
  }
  str[c] = '\0';
}

void state_dec(struct state* buf, int d, int n) {
  for (int i = 0; i < n; i++, d /= 10) {
    put(buf + n - i - 1, '0' + d % 10);
  }
}

void state_str(struct state* buf, const char* str) {
  for (int i = 0; str[i]; i++) {
    put(buf + i, str[i]);
  }
}

void state_time(struct state* buf, time_t time) {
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

void state_bin(struct state* buf, uint32_t x) {
  const int n = 32;
  for (int i = 0; i < n; i++) {
    buf[n - i - 1].dot = x & 1;
    x >>= 1;
  }
}

void state_fill(struct state buf[ROWS][COLS], time_t t) {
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

    state_time(buf[0], totime(next_rst.x0));
    state_time(buf[1], current);
    state_time(buf[2], totime(prev_rst.x0));

    state_bin(buf[1], (uint32_t) current);
    state_bin(buf[2], (uint32_t) count);
  }
}

void switched(bool b) {
  set = b;
}

void selected(int d) {
  value += d;
}

void adjusted(int d) {
  index += d;
}
