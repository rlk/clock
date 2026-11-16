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
double fromtime(time_t t) {
  return ((double) t - 946728000.0) / 86400.0 / 365250.0;
}

// Returns the time in seconds since the Unix Epoch for a Julian millenium.
time_t totime(double T) {
  return (time_t) ((T * 86400.0 * 365250.0) + 946728000.0);
}

// Returns true if two Julian millenia differ by more than 1 second.
int toofar(double A, double B) {
  return fabs((B - A) * 86400.0 * 365250.0) > 1.0;
}

// Returns true if two Julian millenia differ by less than 1 second.
int onesec(double A, double B) {
  return fabs((B - A) * 86400.0 * 365250.0) < 1.0;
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

void rst_update(mutex *m, double T) {
  const double o = 12.0 / 365250.0 / 24.0;

  calculation c;

  if (calcinit(&c, m, rst, location, T, T + RST_D) < 0) {
    calccopy(&next_rst, m, &c);
    calcinit(&prev_rst, m, rst, location, T - o, T - o + RST_D);
  } else {
    calccopy(&prev_rst, m, &c);
    calcinit(&next_rst, m, rst, location, T + o, T + o + RST_D);
  }
}

void work_dirty(mutex *m) {
  m->enter();
  dirty = true;
  m->leave();
}

void work_check(mutex* m) {
  m->enter();
  bool d = dirty;
  dirty  = false;
  m->leave();

  if (d) rst_update(m, fromtime(current));
}

void work_step(mutex* m) {
  static int i = 0;

  if (i == 0 && calctest(&prev_rst, m, toofar))
    calcstep(&prev_rst, m, rst, location);
  if (i == 1 && calctest(&next_rst, m, toofar))
    calcstep(&next_rst, m, rst, location);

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

void state_main(mutex* m, state buf[ROWS][COLS], time_t t) {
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

    state_time(buf[0], totime(calcget(&next_rst, m)));
    state_time(buf[1], current);
    state_time(buf[2], totime(calcget(&prev_rst, m)));

    // state_bin(buf[1], (uint32_t) current);
    // state_bin(buf[2], (uint32_t) count);

    buf[ROWS - 1][COLS - 1].dot = count % 2;
  }
}

void state_work(mutex* m) {
  work_check(m);
  work_step(m);
}

//------------------------------------------------------------------------------

void state_switch(mutex *m, bool b) {
  set = b;
}

void state_select(mutex *m, int d) {
  value += d;
}

void state_adjust(mutex *m, int d) {
  index += d;
  current = set_mday(current, get_mday(current) + d);
  work_dirty(m);
}
