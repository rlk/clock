#include "state.h"

#include <time.h>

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

void text(const char* str, int r, int c, struct state buf[ROWS][COLS]) {
  for (int i = 0; str[i]; i++) {
    buf[r][c + i].digit = str[i];
  }
}

void item(enum item it, int r, int c, struct state buf[ROWS][COLS]) {
  switch (it) {
    case IT_SEC:
      buf[r][c + 0].digit = '0' + it_sec / 10 % 10;
      buf[r][c + 1].digit = '0' + it_sec % 10;
      break;

    case IT_MIN:
      buf[r][c + 0].digit = '0' + it_min / 10 % 10;
      buf[r][c + 1].digit = '0' + it_min % 10;
      break;

    case IT_HOUR:
      buf[r][c + 0].digit = '0' + it_hour / 10 % 10;
      buf[r][c + 1].digit = '0' + it_hour % 10;
      break;

    case IT_MDAY:
      buf[r][c + 0].digit = '0' + it_mday / 10 % 10;
      buf[r][c + 1].digit = '0' + it_mday % 10;
      break;

    case IT_YEAR:
      buf[r][c + 0].digit = '0' + it_year / 1000 % 10;
      buf[r][c + 1].digit = '0' + it_year / 100 % 10;
      buf[r][c + 2].digit = '0' + it_year / 10 % 10;
      buf[r][c + 3].digit = '0' + it_year / 1 % 10;
      break;

    case IT_MON:
      buf[r][c + 0].digit = monstr[it_mon][0];
      buf[r][c + 1].digit = monstr[it_mon][1];
      buf[r][c + 2].digit = monstr[it_mon][2];
      break;

    case IT_WDAY:
      buf[r][c + 0].digit = daystr[it_wday][0];
      buf[r][c + 1].digit = daystr[it_wday][1];
      buf[r][c + 2].digit = daystr[it_wday][2];
      break;
  }
}

void fill(const time_t* clock, struct state buf[ROWS][COLS]) {
  if (set) {
    for (int r = 0; r < ROWS; r++) {
      for (int c = 0; c < COLS; c++) {
        buf[r][c].dot = (index == c) ? 1 : 0;
        buf[r][c].digit = 'O';
        buf[r][c].intensity = (value == c) ? 9 : 0;
      }
    }
  } else {
    struct tm* tm = localtime(clock);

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

    text("Current", 1, 0, buf);
    item(IT_WDAY, 1, 8, buf);
    item(IT_MON, 1, 12, buf);
    item(IT_MDAY, 1, 16, buf);
    item(IT_YEAR, 1, 19, buf);
    item(IT_HOUR, 1, 24, buf);
    item(IT_MIN, 1, 27, buf);
    item(IT_SEC, 1, 30, buf);
  }
}

void switched(bool b) { set = b; }
void selected(int d) { index += d; }
void adjusted(int d) { value += d; }
