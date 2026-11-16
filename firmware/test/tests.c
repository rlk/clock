#include <assert.h>
#include <astro.h>
#include <math.h>
#include <print.h>
#include <state.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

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

static void nop() {
}

static mutex        nomutex    = {nop, nop};
static const double oakpark[2] = {rad(+87.784), rad(+41.885)};

//------------------------------------------------------------------------------

#define MAX 64

void test_ex11ab() {
  const double T0 = (2446895.50000 - 2451545.0) / 36525.0;
  const double T1 = (2446896.30625 - 2451545.0) / 36525.0;
  const double p  = 1e-7;
  char         str[MAX];

  const double s0 = toGMST(T0);
  const double s1 = toGMST(T1);

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(s0) / 15);
  assert_streq(str, "     13.179546339397 (  13ʰ 10ᵐ 46.36682ˢ)");

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(s1) / 15);
  assert_streq(str, "      8.582524882972 (   8ʰ 34ᵐ 57.08958ˢ)");

  solution S;

  sunecl(&S, T0 * 0.1, p);
  sunequ(&S, T0 * 0.1);
  sunloc(&S, T0 * 0.1, 0, 0);

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(S.theta0) / 15);
  assert_streq(str, "     13.179481984797 (  13ʰ 10ᵐ 46.13515ˢ)");
}

void test_p153() {
  const double T = toT(1992, 10, 12.5);
  const double p = 1e-9;
  solution     S;
  char         str[MAX];

  sunecl(&S, T, p);
  sunequ(&S, T);

  snprinta(str, MAX, S.alpha);
  assert_streq(str, "     13.225208076481 (  13ʰ 13ᵐ 30.74908ˢ)");

  snprintd(str, MAX, S.delta);
  assert_streq(str, "     -7.783817531467 (-  7° 47′  1.74311″)");
}

void test_colure() {
  // Astronomical Algorithms, Meeus (1991) Table 26.E
  const char* want[10][4] = {
      {"1991-03-21 03:02:55",   // off by 1 second!?
       "1991-06-21 21:19:46",   //
       "1991-09-23 12:49:04",   //
       "1991-12-22 08:54:38"},  //
      {"1992-03-20 08:49:02",   //
       "1992-06-21 03:15:08",   //
       "1992-09-22 18:43:46",   //
       "1992-12-21 14:44:14"},  //
      {"1993-03-20 14:41:38",   //
       "1993-06-21 09:00:44",   //
       "1993-09-23 00:23:29",   //
       "1993-12-21 20:26:49"},  //
      {"1994-03-20 20:29:01",   //
       "1994-06-21 14:48:33",   //
       "1994-09-23 06:20:14",   //
       "1994-12-22 02:23:44"},  //
      {"1995-03-21 02:15:27",   //
       "1995-06-21 20:35:24",   //
       "1995-09-23 12:14:01",   //
       "1995-12-22 08:17:50"},  //
      {"1996-03-20 08:04:07",   //
       "1996-06-21 02:24:46",   //
       "1996-09-22 18:01:08",   //
       "1996-12-21 14:06:56"},  //
      {"1997-03-20 13:55:42",   //
       "1997-06-21 08:20:59",   //
       "1997-09-22 23:56:49",   //
       "1997-12-21 20:08:05"},  //
      {"1998-03-20 19:55:35",   //
       "1998-06-21 14:03:38",   //
       "1998-09-23 05:38:15",   //
       "1998-12-22 01:57:31"},  //
      {"1999-03-21 01:46:53",   //
       "1999-06-21 19:50:11",   //
       "1999-09-23 11:32:34",   //
       "1999-12-22 07:44:52"},  //
      {"2000-03-20 07:36:19",   //
       "2000-06-21 01:48:46",   //
       "2000-09-22 17:28:40",   //
       "2000-12-21 13:38:30"},  //
  };

  for (int year = 1991; year <= 2000; year++) {
    const double T = toT(year, 8, 1);
    const double p = 1e-9;
    double       M = 0;
    double       J = 0;
    double       S = 0;
    double       D = 0;

    colure(T, p, &M, &J, &S, &D);

    char str[MAX];

    snprintT(str, MAX, M);
    assert_streq(str, want[year - 1991][0]);
    snprintT(str, MAX, J);
    assert_streq(str, want[year - 1991][1]);
    snprintT(str, MAX, S);
    assert_streq(str, want[year - 1991][2]);
    snprintT(str, MAX, D);
    assert_streq(str, want[year - 1991][3]);
  }
}

void test_sunrst() {
  char str[MAX];

  const double T    = toT(2026, 10, 31);
  const double p    = 1e-7;
  const double k[2] = {rad(+87.7845), rad(+41.8851)};

  double P;
  double N;

  sunrst(T, p, k, &P, &N);

  snprintT(str, MAX, P);
  assert_streq(str, "2026-10-30 22:47:44");
  snprintT(str, MAX, N);
  assert_streq(str, "2026-10-31 12:22:30");
}

void test_calc_rst() {
  const double T = toT(2026, 10, 31);
  const double U = T - HALF_DAY;

  calculation n;
  calcinit(&n, &nomutex, rst, oakpark, T, T + RST_D);
  while (calctest(&n, &nomutex, toofar)) calcstep(&n, &nomutex, rst, oakpark);

  calculation p;
  calcinit(&p, &nomutex, rst, oakpark, U, U + RST_D);
  while (calctest(&p, &nomutex, toofar)) calcstep(&p, &nomutex, rst, oakpark);

  char str[MAX];

  snprintT(str, MAX, calcget(&p, &nomutex));
  assert_streq(str, "2026-10-30 22:47:44");
  snprintT(str, MAX, calcget(&n, &nomutex));
  assert_streq(str, "2026-10-31 12:22:29");
}

void test_season() {
  char str[MAX];

  const double T = toT(2026, 10, 31);
  const double p = 1e-9;

  double P;
  double N;

  season(T, p, &P, &N);

  snprintT(str, MAX, P);
  assert_streq(str, "2026-09-23 00:06:21");
  snprintT(str, MAX, N);
  assert_streq(str, "2026-12-21 20:51:22");
}

void test_chart_h() {
  const double L   = rad(+87.7845);
  const double phi = rad(+41.8851);
  const double T0  = toT(2026, 10, 30.5);
  const double T1  = toT(2026, 10, 31.5);
  const double p   = 1e-7;
  const int    n   = 24 * 60;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;

    solution S;

    sunecl(&S, T, p);
    sunequ(&S, T);
    sunloc(&S, T, L, phi);

    printf("%f %.12f\n", 24.0 * (T - T0) * 365250.0 - 12.0, deg(S.h));
  }
}

void test_chart_lambda() {
  const double T0 = toT(2026, 1, 1);
  const double T1 = toT(2027, 1, 1);
  const double p  = 1e-7;
  const int    n  = 365;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;

    solution S;
    sunecl(&S, T, p);

    printf("%f %f %f %f %f\n", (T - T0) * 365250.0,  //
           signedrad(S.lambda),                      //
           signedrad(S.lambda - M_PI / 2.0),         //
           signedrad(S.lambda - M_PI),               //
           signedrad(S.lambda - 3.0 * M_PI / 2.0));
  }
}

void test_chart_seasons() {
  const double T0 = toT(2026, 1, 1);
  const double T1 = toT(2027, 1, 1);
  const double p  = 1e-7;
  const int    n  = 365;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;

    const double M0 = mar(T, NULL);
    const double J0 = jun(T, NULL);
    const double S0 = sep(T, NULL);
    const double D0 = dec(T, NULL);

    double M1;
    double J1;
    double S1;
    double D1;

    colure(T, p, &M1, &J1, &S1, &D1);
    M1 = (M1 - T0) * 1000.0;
    J1 = (J1 - T0) * 1000.0;
    S1 = (S1 - T0) * 1000.0;
    D1 = (D1 - T0) * 1000.0;
    printf("%f %f %f %f %f %f %f %f %f\n", (T - T0) * 365250.0,  //
           signedrad(M0), signedrad(J0), signedrad(S0), signedrad(D0), M1, J1,
           S1, D1);
  }
}

void test_display() {
  state  buf[ROWS][COLS];
  char   str[COLS + 1];
  time_t time = 1791997200;

  state_clear(buf);
  state_main(&nomutex, buf, time);

  // state_digits(buf[0], str);
  // assert_streq(str, "WED DEC 31 1969 18 00 00 CST    ");
  state_digits(buf[1], str);
  assert_streq(str, "WED OCT 14 2O26 12 OO OO CDT    ");
  // state_digits(buf[2], str);
  // assert_streq(str, "WED DEC 31 1969 18 00 00 CST    ");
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

  test_ex11ab();
  test_colure();
  test_p153();
  test_sunrst();
  test_calc_rst();
  test_season();
  test_display();

  return 0;
}
