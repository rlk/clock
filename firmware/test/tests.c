#include <assert.h>
#include <astro.h>
#include <calc.h>
#include <math.h>
#include <print.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <unit.h>
#include <work.h>

//------------------------------------------------------------------------------

#define RD "\033[0;31m"
#define GR "\033[0;32m"
#define YL "\033[0;33m"
#define BL "\033[0;34m"
#define MG "\033[0;35m"
#define CY "\033[0;36m"
#define WH "\033[0;37m"
#define NO "\033[0m"

#define DQ BL "\"" NO
#define EQ BL " == " NO
#define NE BL " != " NO

void _assert_eq(double a, double b, const char* file, int line) {
  if (a != b) {
    fprintf(stderr,
            RD "Assertion failed: " NO      //
            DQ "%.17g" DQ NE DQ "%.17g" DQ  //
            RD " at %s:%d\n" NO,            //
            a, b, file, line);
    // abort();
  }
}

void _assert_streq(const char* a, const char* b, const char* file, int line) {
  if (strcmp(a, b) != 0) {
    fprintf(stderr,
            RD "Assertion failed: " NO  //
            DQ "%s" DQ NE DQ "%s" DQ    //
            RD " at %s:%d\n" NO,        //
            a, b, file, line);
    // abort();
  }
}

#define assert_eq(a, b) _assert_eq(a, b, __FILE__, __LINE__)
#define assert_streq(a, b) _assert_streq(a, b, __FILE__, __LINE__)

//------------------------------------------------------------------------------

#define STRMAX 64

static void empty() {
}

static mutex        nop        = {empty, empty};
static const double oakpark[2] = {rad(+87.784), rad(+41.885)};

//------------------------------------------------------------------------------

// Meeus, Example 11.a (p.84)
void test_example11a() {
  char str[STRMAX];

  const double T = (2446895.50000 - 2451545.0) / 36525.0;

  snprint3(str, STRMAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(toGMST(T)) / 15);
  assert_streq(str, "     13.179546339397 (  13ʰ 10ᵐ 46.36682ˢ)");

  solution S;

  sunecl(&S, T * 0.1, 1e-7);
  sunequ(&S, T * 0.1);
  sunloc(&S, T * 0.1, 0, 0);

  snprint3(str, STRMAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(S.theta0) / 15);
  assert_streq(str, "     13.179481984797 (  13ʰ 10ᵐ 46.13515ˢ)");
}

// Meeus, Example 11.b (p.85)
void test_example11b() {
  char str[STRMAX];

  const double T = (2446896.30625 - 2451545.0) / 36525.0;

  snprint3(str, STRMAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(toGMST(T)) / 15);
  assert_streq(str, "      8.582524882972 (   8ʰ 34ᵐ 57.08958ˢ)");
}

// Meeus, Example 24.a (p.153)
void test_example24a() {
  const double T = toT(1992, 10, 12.5);
  const double p = 1e-9;
  solution     S;
  char         str[STRMAX];

  sunecl(&S, T, p);
  sunequ(&S, T);

  snprinta(str, STRMAX, S.alpha);
  assert_streq(str, "     13.225208076481 (  13ʰ 13ᵐ 30.74908ˢ)");

  snprintd(str, STRMAX, S.delta);
  assert_streq(str, "     -7.783817531467 (-  7° 47′  1.74311″)");
}

// Meeus, Table 26.E (p.170)
void test_table26e() {
  const char* want[10][4] = {
      {"1991-03-21 03:02:55 UTC",   // off by 1 second!?
       "1991-06-21 21:19:46 UTC",   //
       "1991-09-23 12:49:04 UTC",   //
       "1991-12-22 08:54:38 UTC"},  //
      {"1992-03-20 08:49:02 UTC",   //
       "1992-06-21 03:15:08 UTC",   //
       "1992-09-22 18:43:46 UTC",   //
       "1992-12-21 14:44:14 UTC"},  //
      {"1993-03-20 14:41:38 UTC",   //
       "1993-06-21 09:00:44 UTC",   //
       "1993-09-23 00:23:29 UTC",   //
       "1993-12-21 20:26:49 UTC"},  //
      {"1994-03-20 20:29:01 UTC",   //
       "1994-06-21 14:48:33 UTC",   //
       "1994-09-23 06:20:14 UTC",   //
       "1994-12-22 02:23:44 UTC"},  //
      {"1995-03-21 02:15:27 UTC",   //
       "1995-06-21 20:35:24 UTC",   //
       "1995-09-23 12:14:01 UTC",   //
       "1995-12-22 08:17:50 UTC"},  //
      {"1996-03-20 08:04:07 UTC",   //
       "1996-06-21 02:24:46 UTC",   //
       "1996-09-22 18:01:08 UTC",   //
       "1996-12-21 14:06:56 UTC"},  //
      {"1997-03-20 13:55:42 UTC",   //
       "1997-06-21 08:20:59 UTC",   //
       "1997-09-22 23:56:49 UTC",   //
       "1997-12-21 20:08:05 UTC"},  //
      {"1998-03-20 19:55:35 UTC",   //
       "1998-06-21 14:03:38 UTC",   //
       "1998-09-23 05:38:15 UTC",   //
       "1998-12-22 01:57:31 UTC"},  //
      {"1999-03-21 01:46:53 UTC",   //
       "1999-06-21 19:50:11 UTC",   //
       "1999-09-23 11:32:34 UTC",   //
       "1999-12-22 07:44:52 UTC"},  //
      {"2000-03-20 07:36:19 UTC",   //
       "2000-06-21 01:48:46 UTC",   //
       "2000-09-22 17:28:40 UTC",   //
       "2000-12-21 13:38:30 UTC"},  //
  };

  for (int year = 1991; year <= 2000; year++) {
    const double m0 = toT(year, 3, 20);
    const double j0 = toT(year, 6, 21);
    const double s0 = toT(year, 9, 22);
    const double d0 = toT(year, 12, 21);

    calculation m;
    calculation j;
    calculation s;
    calculation d;

    calc_init(&m, mar, oakpark, m0 - 2 * DAYS, m0 + 2 * DAYS);
    while (calc_test(&m, toofar)) calc_step(&m, mar, oakpark);

    calc_init(&j, jun, oakpark, j0 - 2 * DAYS, j0 + 2 * DAYS);
    while (calc_test(&j, toofar)) calc_step(&j, jun, oakpark);

    calc_init(&s, sep, oakpark, s0 - 2 * DAYS, s0 + 2 * DAYS);
    while (calc_test(&s, toofar)) calc_step(&s, sep, oakpark);

    calc_init(&d, dec, oakpark, d0 - 2 * DAYS, d0 + 2 * DAYS);
    while (calc_test(&d, toofar)) calc_step(&d, dec, oakpark);

    char str[STRMAX];

    snprintT(str, STRMAX, calc_value(&m));
    assert_streq(str, want[year - 1991][0]);
    snprintT(str, STRMAX, calc_value(&j));
    assert_streq(str, want[year - 1991][1]);
    snprintT(str, STRMAX, calc_value(&s));
    assert_streq(str, want[year - 1991][2]);
    snprintT(str, STRMAX, calc_value(&d));
    assert_streq(str, want[year - 1991][3]);
  }
}

void test_calc_xit() {
  const double T = toT(2026, 10, 31) + DAYS * oakpark[0] / 2.0 / M_PI;

  calculation c;

  calc_init(&c, lha, oakpark, T - 0.5 * HOURS, T + 0.5 * HOURS);
  while (calc_test(&c, toofar)) calc_step(&c, lha, oakpark);

  char str[STRMAX];

  snprintT(str, STRMAX, calc_value(&c));
  assert_streq(str, "2026-10-31 17:34:44 UTC");
}

void test_calc_rst() {
  // T gives mean local noon
  const double T = toT(2026, 10, 31) + DAYS * oakpark[0] / 2.0 / M_PI;

  calculation p;
  calculation m;
  calculation n;

  // Find the local meredian transit of the sun (apparent noon).
  calc_init(&m, lha, oakpark, T - 0.5 * HOURS, T + 0.5 * HOURS);
  while (calc_test(&m, toofar)) calc_step(&m, lha, oakpark);

  const double x0 = T;
  const double x1 = m.x0;

  calc_init(&m, rst, oakpark, x0, x1);

  const double y0 = m.y0;
  const double y1 = m.y1;

  if (y0 > 0) {
    // if the sun rises today

    if (y1 > 0) {
      // If the sun is up
      calc_init(&p, rst, oakpark, x1 - 0.5 * DAYS, x1);
      calc_init(&n, rst, oakpark, x1, x1 + 0.5 * DAYS);

    } else if (x0 < x1) {
      // If the sun is down and T is before noon
      calc_init(&p, rst, oakpark, x1 - DAYS, x1 - 0.5 * DAYS);
      calc_init(&n, rst, oakpark, x1 - 0.5 * DAYS, x1);

    } else {
      // If the sun is down and T is after noon
      calc_init(&p, rst, oakpark, x1, x1 + 0.5 * DAYS);
      calc_init(&n, rst, oakpark, x1 + 0.5 * DAYS, x1 + DAYS);
    }

    while (calc_test(&p, toofar)) calc_step(&p, rst, oakpark);
    while (calc_test(&n, toofar)) calc_step(&n, rst, oakpark);
  }
  char str[STRMAX];

  snprintT(str, STRMAX, calc_value(&p));
  assert_streq(str, "2026-10-31 12:22:29 UTC");
  snprintT(str, STRMAX, m.x1);
  assert_streq(str, "2026-10-31 17:34:44 UTC");
  snprintT(str, STRMAX, calc_value(&n));
  assert_streq(str, "2026-10-31 22:46:26 UTC");
}

void test_clk_main() {
  unit   buf[ROWS][COLS];
  char   str[COLS + 1];
  time_t time = 1791997200;

  unitclr(buf);

  clk_time(&nop, time);
  clk_main(&nop, buf);

  // unitdigs(buf[0], str);
  // assert_streq(str, "WED DEC 31 1969 18 00 00 CST    ");
  unitdigs(buf[1], str);
  assert_streq(str, "WED OCT 14 2O26 12 OO OO CDT    ");
  // unitdigs(buf[2], str);
  // assert_streq(str, "WED DEC 31 1969 18 00 00 CST    ");
}

void test_clk_work() {
  unit   buf[ROWS][COLS];
  time_t time = 1793466000;

  unitclr(buf);

  clk_time(&nop, time);
  clk_work(&nop, WORK_GO);
  clk_main(&nop, buf);

  char n[COLS + 1];
  char m[COLS + 1];
  char p[COLS + 1];

  unitdigs(buf[0], n);
  unitdigs(buf[1], m);
  unitdigs(buf[2], p);

  assert_streq(n, "SAT OCT 31 2O26 17 46 26 CDT    ");
  assert_streq(m, "SAT OCT 31 2O26 12 OO OO CDT    ");
  assert_streq(p, "SAT OCT 31 2O26 O7 22 29 CDT    ");
}

void test_chart_altitude() {
  const double T0 = toT(2026, 10, 1);
  const double T1 = toT(2026, 10, 14);
  const int    n  = 500;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;
    const double h = rst(T, oakpark);

    printf("%f %f\n", (T - T0) * 365250.0, deg(h));
  }
}

int main(int argc, char** argv) {
  setenv("TZ", "CST6CDT,M3.2.0,M11.1.0", 1);
  tzset();

  int c;

  while ((c = getopt(argc, argv, "p")) != -1) {
    switch (c) {
      case 'p':
        test_chart_altitude();
        return 0;
    }
  }

  test_example11a();
  test_example11b();
  test_example24a();
  test_table26e();
  test_calc_rst();
  test_calc_xit();
  test_clk_main();
  test_clk_work();

  return 0;
}
