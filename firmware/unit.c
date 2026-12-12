#include "unit.h"

#include <set.h>
#include <stdint.h>
#include <sys/time.h>
#include <time.h>

static const char monstr[12][4] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
};

static const char* daystr[7] = {
    " Sunday",  //
    " Monday",  //
    "Tuesday",  //
    " Wednes",  //
    "  Thurs",  //
    " Friday",  //
    "  Satur",  //

};

static void put(unit* s, char c) {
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

void unitclr(unit buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

void unitbin(unit* buf, uint32_t x) {
  const int n = 32;
  for (int i = 0; i < n; i++) {
    buf[n - i - 1].dot = x & 1;
    x >>= 1;
  }
}

void unitdec(unit* buf, int d, int n) {
  for (int i = 0; i < n; i++, d /= 10) {
    put(buf + n - i - 1, '0' + d % 10);
  }
}

void unitstr(unit* buf, const char* str, int n) {
  for (int i = 0; str[i] && i < n; i++) {
    put(buf + i, str[i]);
  }
}

void unitint(unit* buf, int n, int k) {
  for (int i = 0; i < n; i++) {
    buf[i].intensity = k;
  }
}

void unittime(unit* buf, time_t t, const char* label) {
  struct tm tm;

  localtime_r(&t, &tm);

  tm.tm_year += 1900;

  unitstr(buf + 0, daystr[tm.tm_wday], 7);
  unitstr(buf + 8, monstr[tm.tm_mon], 3);
  unitdec(buf + 12, tm.tm_mday, 2);
  unitdec(buf + 15, tm.tm_year, 4);

  unitdec(buf + 20, tm.tm_hour, 2);
  unitdec(buf + 23, tm.tm_min, 2);
  unitdec(buf + 26, tm.tm_sec, 2);

  unitstr(buf + 29, tzname[tm.tm_isdst], 3);
  unitstr(buf + 0, label, 8);
}

void unititem(unit* buf, int e, int k) {
  switch (e) {
    case T_MONTH:
      unitint(buf + 8, 3, k);
      break;
    case T_DAY:
      unitint(buf + 12, 2, k);
      break;
    case T_YEAR:
      unitint(buf + 15, 4, k);
      break;
    case T_HOUR:
      unitint(buf + 20, 2, k);
      break;
    case T_MINUTE:
      unitint(buf + 23, 2, k);
      break;
    case T_SECOND:
      unitint(buf + 26, 2, k);
      break;
    case T_TIMEZONE:
      unitint(buf + 29, 3, k);
      break;
  }
}

void unitdigs(unit* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].digit;
  }
  str[c] = '\0';
}

void unitdots(unit* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].dot ? '.' : ' ';
  }
  str[c] = '\0';
}

void unitints(unit* buf, char* str) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].intensity;
  }
  str[c] = '\0';
}
