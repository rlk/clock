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
  }
}

void _assert_streq(const char* a, const char* b, const char* file, int line) {
  if (strcmp(a, b) != 0) {
    fprintf(stderr,
            RD "Assertion failed: " NO  //
            DQ "%s" DQ NE DQ "%s" DQ    //
            RD " at %s:%d\n" NO,        //
            a, b, file, line);
  }
}

#define assert_eq(a, b) _assert_eq(a, b, __FILE__, __LINE__)
#define assert_streq(a, b) _assert_streq(a, b, __FILE__, __LINE__)

//------------------------------------------------------------------------------

#define STRMAX 64

static const double oakpark[2] = {rad(+87.784), rad(+41.885)};

//------------------------------------------------------------------------------

// Meeus, Example 11.a (p.84)
static void test_example11a() {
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
static void test_example11b() {
  char str[STRMAX];

  const double T = (2446896.30625 - 2451545.0) / 36525.0;

  snprint3(str, STRMAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(toGMST(T)) / 15);
  assert_streq(str, "      8.582524882972 (   8ʰ 34ᵐ 57.08958ˢ)");
}

// Meeus, Example 24.a (p.153)
static void test_example24a() {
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
static void test_table26e() {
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

static void test_clk_work_horizons() {
  const char* set30  = " Sunset OCT 3O 2O26 17 47 43 CDT";
  const char* rise31 = "Sunrise OCT 31 2O26 O7 22 29 CDT";
  const char* set31  = " Sunset OCT 31 2O26 17 46 26 CDT";
  const char* rise01 = "Sunrise NOV O1 2O26 O6 23 42 CST";

  struct test {
    time_t      time;
    const char* prev;
    const char* next;
  };
  const struct test test[] = {
      {1793415600, set30, rise31},  // FRI OCT 30 2026 22:00:00 CDT
      {1793422800, set30, rise31},  // SAT OCT 31 2026 00:00:00 CDT
      {1793437200, set30, rise31},  // SAT OCT 31 2026 04:00:00 CDT
      {1793458800, rise31, set31},  // SAT OCT 31 2026 10:00:00 CDT
      {1793466000, rise31, set31},  // SAT OCT 31 2026 12:00:00 CDT
      {1793473200, rise31, set31},  // SAT OCT 31 2026 14:00:00 CDT
      {1793502000, set31, rise01},  // SAT OCT 31 2026 22:00:00 CDT
      {1793509200, set31, rise01},  // SUN NOV 01 2026 00:00:00 CDT
      {1793527200, set31, rise01},  // SUN NOV 01 2026 04:00:00 CST
  };
  const int n = sizeof(test) / sizeof(struct test);

  unit buf[ROWS][COLS];
  unitclr(buf);

  for (int i = 0; i < n; i++) {
    clk_init(0, 0, 0);
    clk_time(test[i].time);

    assert(clk_work() == false);

    clk_main(buf);

    char p[COLS + 1];
    char n[COLS + 1];

    unitdigs(buf[2], p);
    unitdigs(buf[0], n);

    assert_streq(p, test[i].prev);
    assert_streq(n, test[i].next);
  }
}

static void test_clk_work_seasons() {
  struct test {
    time_t      time;
    const char* prev;
    const char* next;
  };
  const struct test test[] = {
      {-1028962800,                         // Sun May 24 12:00:00 CDT 1937
       "Equinox MAR 2O 1937 18 4S 3O CST",  //
       "Solstce JUN 21 1937 14 12 26 CST"},
      {-15058800,                           // Thu Jul 10 12:00:00 CDT 1969
       "Solstce JUN 21 1969 O7 SS 44 CST",  //
       "Equinox SEP 22 1969 23 O7 3S CST"},
      {+1414774800,                         // Fri Oct 31 12:00:00 CDT 2014
       "Equinox SEP 22 2O14 21 3O 11 CDT",  //
       "Solstce DEC 21 2O14 17 O4 O8 CST"},
      {+220644000,                          // Tue Dec 28 12:00:00 CST 1976
       "Solstce DEC 21 1976 11 3S S6 CST",  //
       "Equinox MAR 2O 1977 12 43 OS CDT"},
  };
  const int n = sizeof(test) / sizeof(struct test);

  unit buf[ROWS][COLS];
  unitclr(buf);

  clk_select(1);

  for (int i = 0; i < n; i++) {
    clk_init(0, 0, 0);
    clk_time(test[i].time);

    assert(clk_work() == false);
    assert(clk_work() == false);
    assert(clk_work() == false);

    clk_main(buf);

    char p[COLS + 1];
    char n[COLS + 1];

    unitdigs(buf[2], p);
    unitdigs(buf[0], n);

    assert_streq(p, test[i].prev);
    assert_streq(n, test[i].next);
  }
}

static void test_chart_altitude() {
  const double T0 = toT(2026, 10, 1);
  const double T1 = toT(2026, 10, 14);
  const int    n  = 500;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;
    const double h = alt(T, oakpark);

    printf("%f %f\n", (T - T0) * 365250.0, deg(h));
  }
}

void test_chart_seasons() {
  const double T0 = toT(2026, 1, 1);
  const double T1 = toT(2027, 1, 1);
  const int    n  = 365;

  for (int i = 0; i <= n; i++) {
    const double T  = T0 + (T1 - T0) * i / n;
    const double M0 = mar(T, NULL);
    const double J0 = jun(T, NULL);
    const double S0 = sep(T, NULL);
    const double D0 = dec(T, NULL);

    printf("%f %f %f %f %f \n", (T - T0) * 365250.0,  //
           signedrad(M0), signedrad(J0), signedrad(S0), signedrad(D0));
  }
}

int main(int argc, char** argv) {
  setenv("TZ", "CST6CDT,M3.2.0,M11.1.0", 1);
  tzset();

  int c;

  while ((c = getopt(argc, argv, "p")) != -1) {
    switch (c) {
      case 'p':
        test_chart_seasons();
        return 0;
    }
  }

  test_example11a();
  test_example11b();
  test_example24a();
  test_table26e();

  test_clk_work_horizons();
  test_clk_work_seasons();

  return 0;
}
