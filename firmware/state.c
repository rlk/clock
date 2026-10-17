#include <math.h>
#include <stdio.h>
#include <time.h>

#include "state.h"

enum item {
  IT_SEC = 0,
  IT_MIN,
  IT_HOUR,
  IT_MDAY,
  IT_MON,
  IT_YEAR,
  IT_WDAY,
};

static bool set = false;
static int index = 0;
static int value = 0;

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

void decimal(int d, int n, int r, int c, struct state buf[ROWS][COLS]) {
  for (int i = 0; i < n; i++, d /= 10) {
    buf[r][c + n - i - 1].digit = '0' + d % 10;
  }
}

void string(const char* str, int r, int c, struct state buf[ROWS][COLS]) {
  for (int i = 0; str[i]; i++) {
    buf[r][c + i].digit = str[i];
  }
}

void item(enum item it, int r, int c, struct state buf[ROWS][COLS]) {
  switch (it) {
    case IT_SEC:
      decimal(it_sec, 2, r, c, buf);
      break;

    case IT_MIN:
      decimal(it_min, 2, r, c, buf);
      break;

    case IT_HOUR:
      decimal(it_hour, 2, r, c, buf);
      break;

    case IT_MDAY:
      decimal(it_mday, 2, r, c, buf);
      break;

    case IT_YEAR:
      decimal(it_year, 4, r, c, buf);
      break;

    case IT_MON:
      string(monstr[it_mon], r, c, buf);
      break;

    case IT_WDAY:
      string(daystr[it_wday], r, c, buf);
      break;
  }
}

void fill(time_t epoch, struct state buf[ROWS][COLS]) {
  if (set) {
    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot = (index == c) ? 1 : 0;
        buf[r][c].digit = 'O';
        buf[r][c].intensity = (value == c) ? 9 : 0;
      }
    }
  } else {
    struct tm* tm = localtime(&epoch);

    it_sec = tm->tm_sec;
    it_min = tm->tm_min;
    it_hour = tm->tm_hour;
    it_mday = tm->tm_mday;
    it_mon = tm->tm_mon;
    it_year = tm->tm_year + 1900;
    it_wday = tm->tm_wday;

    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot = 0;
        buf[r][c].digit = ' ';
        buf[r][c].intensity = 3;
      }
    }

    string("Current", 1, 0, buf);
    item(IT_WDAY, 1, 8, buf);
    item(IT_MON, 1, 12, buf);
    item(IT_MDAY, 1, 16, buf);
    item(IT_YEAR, 1, 19, buf);
    item(IT_HOUR, 1, 24, buf);
    item(IT_MIN, 1, 27, buf);
    item(IT_SEC, 1, 30, buf);
  }
}

void switched(bool b) {
  set = b;
}

void selected(int d) {
  index += d;
}

void adjusted(int d) {
  value += d;
}
