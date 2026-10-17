#include <assert.h>
#include <math.h>
#include <state.h>
#include <event.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

//------------------------------------------------------------------------------

#define BL "\033[0;34m"
#define NO "\033[0m"

#define DQ BL "\"" NO
#define EQ BL " == " NO
#define NL "\n"

void _assert_streq(const char* a, const char* b, const char* file, int line) {
  if (strcmp(a, b) != 0) {
    fprintf(stderr, "Assertion failed: \"%s\" != \"%s\", %s:%d\n",  //
            a, b, file, line);
  }
  printf(DQ "%s" DQ EQ DQ "%s" DQ NL, a, b);
}

#define assert_streq(a, b) _assert_streq(a, b, __FILE__, __LINE__)

//------------------------------------------------------------------------------

static void clearall(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

#if 0
static void putheader() {
  for (int c = 0; c < COLS; c++) {
    putchar('0' + c / 10);
  }
  putchar('\n');

  for (int c = 0; c < COLS; c++) {
    putchar('0' + c % 10);
  }
  putchar('\n');
}
#endif

static void putdigits(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      putchar(buf[r][c].digit);
    }
    putchar('\n');
  }
}

//------------------------------------------------------------------------------

void test_solar() {
  const double latitude  = 41.885033;
  const double longitude = -87.7845;

  const time_t epoch0        = 1791936000;  // 2026-10-14 00:00:00 UTC
  const time_t epoch1        = 1791979200;  // 2026-10-14 12:00:00 UTC
  const time_t epoch2        = 1791997200;  // 2026-10-14 17:00:00 UTC
  const char* format         = "%Y-%m-%d %H:%M:%S %Z";
  const char* want_sunrise   = "2026-10-14 12:02:46 UTC";
  const char* want_sunset    = "2026-10-14 23:11:26 UTC";
  const char* want_prev_time = "2026-09-23 00:05:03 UTC";
  const char* want_next_time = "2026-12-21 20:45:11 UTC";

  time_t sunrise;
  time_t sunset;
  time_t prev_time;
  time_t next_time;
  const char* next_name;
  const char* prev_name;
  char str[64];

  assert(sunriseset(epoch0, latitude, longitude, &sunrise, &sunset));
  season(epoch0, &prev_time, &prev_name, &next_time, &next_name);

  strftime(str, sizeof(str), format, gmtime(&sunrise));
  assert_streq(str, want_sunrise);
  strftime(str, sizeof(str), format, gmtime(&sunset));
  assert_streq(str, want_sunset);
  strftime(str, sizeof(str), format, gmtime(&prev_time));
  assert_streq(str, want_prev_time);
  assert_streq(prev_name, "Autumn");
  strftime(str, sizeof(str), format, gmtime(&next_time));
  assert_streq(str, want_next_time);
  assert_streq(next_name, "Winter");

  assert(sunriseset(epoch1, latitude, longitude, &sunrise, &sunset));
  season(epoch1, &prev_time, &prev_name, &next_time, &next_name);

  strftime(str, sizeof(str), format, gmtime(&sunrise));
  assert_streq(str, want_sunrise);
  strftime(str, sizeof(str), format, gmtime(&sunset));
  assert_streq(str, want_sunset);
  strftime(str, sizeof(str), format, gmtime(&prev_time));
  assert_streq(str, want_prev_time);
  assert_streq(prev_name, "Autumn");
  strftime(str, sizeof(str), format, gmtime(&next_time));
  assert_streq(str, want_next_time);
  assert_streq(next_name, "Winter");

  assert(sunriseset(epoch2, latitude, longitude, &sunrise, &sunset));
  season(epoch2, &prev_time, &prev_name, &next_time, &next_name);

  strftime(str, sizeof(str), format, gmtime(&sunrise));
  assert_streq(str, want_sunrise);
  strftime(str, sizeof(str), format, gmtime(&sunset));
  assert_streq(str, want_sunset);
  strftime(str, sizeof(str), format, gmtime(&prev_time));
  assert_streq(str, want_prev_time);
  assert_streq(prev_name, "Autumn");
  strftime(str, sizeof(str), format, gmtime(&next_time));
  assert_streq(str, want_next_time);
  assert_streq(next_name, "Winter");
}

void test_display() {
  struct state buf[ROWS][COLS];
  time_t epoch = 1791997200;

  clearall(buf);
  fill(epoch, buf);
  putdigits(buf);
}

int main() {
  test_solar();
  // test_display();

  return 0;
}
