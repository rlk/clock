#include "state.h"

#include <astro.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

static time_t current        = 0;  // Current time
static time_t prev_sun_cross = 0;  // Previous sunrise or sunset
static time_t next_sun_cross = 0;  // Next sunrise or sunset
static time_t prev_colure    = 0;  // Previous equinox or solstice
static time_t next_colure    = 0;  // Next equinox or solstice
static time_t prev_apsis     = 0;  // Previous perihelion or aphelion
static time_t next_apsis     = 0;  // Next perihelion or aphelion

static double position[] = {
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

//------------------------------------------------------------------------------

static void recalculate0() {
  const double T = fromtime(current);
  double       N = T;
  double       P = T;

  sunrst(T, 1e-7, position, &P, &N);

  prev_sun_cross = totime(P);
  next_sun_cross = totime(N);
}

static void recalculate() {
  const double T = fromtime(current);
  double       P = T;
  double       N = T;

  season(T, 1e-9, &P, &N);

  prev_colure = totime(P);
  next_colure = totime(N);
}

//------------------------------------------------------------------------------

static char put(struct state* s, char c) {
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

void state_fill(struct state buf[ROWS][COLS], time_t t) {
  current = t;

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

    // state_time(buf[0], next_sun_cross);
    state_time(buf[0], next_colure);
    state_time(buf[1], current);
    state_time(buf[2], prev_colure);
    // state_time(buf[2], prev_sun_cross);
  }
}

void switched(bool b) {
  set = b;
  if (!set) {
    recalculate();
  }
}

void selected(int d) {
  value += d;
}

void adjusted(int d) {
  index += d;
}
