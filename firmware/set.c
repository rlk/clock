#include "set.h"

#include <stdlib.h>
#include <sys/time.h>
#include <time.h>

//------------------------------------------------------------------------------

// Get a time value's day-of-the-month.
static int get_mday(time_t t) {
  struct tm tm;

  localtime_r(&t, &tm);

  return tm.tm_mday;
}

// Set a time value's day-of-the-month.
static time_t set_mday(time_t t, int mday) {
  struct tm      tm;
  struct timeval tv;

  localtime_r(&t, &tm);

  tm.tm_mday = mday;
  tv.tv_sec  = mktime(&tm);
  tv.tv_usec = 0;

  settimeofday(&tv, NULL);

  return tv.tv_sec;
}

// Add to a time value's day-of-the-month.
static time_t add_mday(time_t t, int d) {
  return set_mday(t, get_mday(t) + d);
}

//------------------------------------------------------------------------------

// Get the current time to struct tm.
static void get_time(struct timeval* tv, struct tm* tm) {
  gettimeofday(tv, NULL);
  localtime_r(&tv->tv_sec, tm);
}

// Set the current time from struct tm.
static void set_time(struct timeval* tv, struct tm* tm) {
  tv->tv_sec  = mktime(tm);
  settimeofday(tv, NULL);
}

//------------------------------------------------------------------------------

void set_init() {
  struct timeval tv = {1794852000, 0};
  settimeofday(&tv, NULL);

  setenv("TZ", "CST6CDT,M3.2.0,M11.1.0", 1);
  tzset();
}

void dec_mday() {
  struct timeval tv;
  struct tm      tm;
  get_time(&tv, &tm);
  tm.tm_mday--;
  set_time(&tv, &tm);
}

void inc_mday() {
  struct timeval tv;
  struct tm      tm;
  get_time(&tv, &tm);
  tm.tm_mday++;
  set_time(&tv, &tm);
}
