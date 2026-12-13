#include "set.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>

//------------------------------------------------------------------------------

static int zoneindex = 5;

// Change the field of struct tm indicated by enum e.
static void change(struct tm* tm, int e, int d) {
  switch (e) {
    case T_MONTH:
      tm->tm_mon += d;
      break;
    case T_DAY:
      tm->tm_mday += d;
      break;
    case T_YEAR:
      tm->tm_year += d;
      break;
    case T_HOUR:
      tm->tm_hour += d;
      break;
    case T_MINUTE:
      tm->tm_min += d;
      break;
    case T_SECOND:
      tm->tm_sec += d;
      break;
    case T_TIMEZONE:
      zoneindex = (((zoneindex + d) % 24) + 24) % 24;
      setenv("TZ", timezones[zoneindex], 1);
      tzset();
      break;
  }
}

// Get the current time to struct tm.
static void get_all(struct timeval* tv, struct tm* tm) {
  gettimeofday(tv, NULL);
  localtime_r(&tv->tv_sec, tm);
}

// Set the current time from struct tm.
static void set_all(struct timeval* tv, struct tm* tm) {
  tv->tv_sec = mktime(tm);
  settimeofday(tv, NULL);
}

//------------------------------------------------------------------------------

void set_init() {
  struct timeval tv = {1794852000, 0};
  settimeofday(&tv, NULL);

  setenv("TZ", timezones[zoneindex], 1);
  tzset();
}

void set_time(time_t t) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  tv.tv_sec = t;
  settimeofday(&tv, NULL);
}

void set_add(int e, int d) {
  struct timeval tv;
  struct tm      tm;
  get_all(&tv, &tm);
  change(&tm, e, d);
  set_all(&tv, &tm);
}
