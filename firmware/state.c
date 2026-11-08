#include "state.h"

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

void state_dec(int d, int n, struct state* buf) {
  for (int i = 0; i < n; i++, d /= 10) {
    buf[n - i - 1].digit = '0' + d % 10;
  }
}

void state_str(const char* str, struct state* buf) {
  for (int i = 0; str[i]; i++) {
    buf[i].digit = str[i];
  }
}

static void state_time(time_t time, struct state* buf) {
  struct tm tm;

  localtime_r(&time, &tm);

  tm.tm_year += 1900;

  state_str(daystr[tm.tm_wday], buf + 0);
  state_str(monstr[tm.tm_mon], buf + 4);
  state_dec(tm.tm_mday, 2, buf + 8);
  state_dec(tm.tm_year, 4, buf + 11);
  state_dec(tm.tm_hour, 2, buf + 16);
  state_dec(tm.tm_min, 2, buf + 19);
  state_dec(tm.tm_sec, 2, buf + 22);
  state_str(tm.tm_zone, buf + 25);
}

void fill(time_t current, struct state buf[ROWS][COLS]) {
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

    state_time(next_sun_cross, buf[0]);
    state_time(current, buf[1]);
    state_time(prev_sun_cross, buf[2]);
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
