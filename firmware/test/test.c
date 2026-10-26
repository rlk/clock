#include <assert.h>
#include <astro.h>
#include <event.h>
#include <math.h>
#include <state.h>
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

void test_astro() {
  const char* spc = "\t";

  verbose = 0;
  for (int year = 1991; year <= 2000; year++) {
    char marstr[64];
    char junstr[64];
    char sepstr[64];
    char decstr[64];

    sprintT(marstr, zero(mar, toT(year, 3, 15), toT(year, 3, 25), 1e-10));
    sprintT(junstr, zero(jun, toT(year, 6, 15), toT(year, 6, 25), 1e-10));
    sprintT(sepstr, zero(sep, toT(year, 9, 15), toT(year, 9, 25), 1e-10));
    sprintT(decstr, zero(dec, toT(year, 12, 15), toT(year, 12, 25), 1e-10));

    printf("%s%s%s%s%s%s%s\n", marstr, spc, junstr, spc, sepstr, spc, decstr);
  }

#if 0
  double alpha;
  double delta;

  verbose = 1;
  cal_mjd(10, 13, 1992, &mj);
  sunequ((mj - 36525.0) / 365250.0, &alpha, &delta);
#endif
}

void test_display() {
  struct state buf[ROWS][COLS];
  time_t       epoch = 1791997200;

  clearall(buf);
  fill(epoch, buf);
  putdigits(buf);
}

int main() {
  test_astro();
  // test_display();

  return 0;
}
