#include <assert.h>
#include <astro.h>
#include <event.h>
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

static void clearall(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot       = 0;
      buf[r][c].digit     = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

static void strrow(char* str, struct state buf[COLS]) {
  int c;
  for (c = 0; c < COLS; c++) {
    str[c] = buf[c].digit;
  }
  str[c] = '\0';
}

//------------------------------------------------------------------------------

#define MAX 64

void test_ex11ab() {
  const double T0 = (2446895.50000 - 2451545.0) / 36525.0;
  const double T1 = (2446896.30625 - 2451545.0) / 36525.0;
  char         str[MAX];

  const double s0 = toGMST(T0);
  const double s1 = toGMST(T1);

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(s0) / 15);
  assert_streq(str, "     13.179546339397 (  13ʰ 10ᵐ 46.36682ˢ)");

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(s1) / 15);
  assert_streq(str, "      8.582524882972 (   8ʰ 34ᵐ 57.08958ˢ)");

  solution S;

  sunecl(&S, T0 * 0.1);
  sunequ(&S, T0 * 0.1);
  sunloc(&S, T0 * 0.1, 0, 0);

  snprint3(str, MAX, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", deg(S.theta0) / 15);
  assert_streq(str, "     13.179481984797 (  13ʰ 10ᵐ 46.13515ˢ)");
}

void test_solequ() {
  const double p = 1e-9;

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
    char str[MAX];

    snprintT(str, MAX, secant(mar, toT(year, 3, 21), toT(year, 3, 22), 0, p));
    assert_streq(str, want[year - 1991][0]);

    snprintT(str, MAX, secant(jun, toT(year, 6, 21), toT(year, 6, 22), 0, p));
    assert_streq(str, want[year - 1991][1]);

    snprintT(str, MAX, secant(sep, toT(year, 9, 21), toT(year, 9, 22), 0, p));
    assert_streq(str, want[year - 1991][2]);

    snprintT(str, MAX, secant(dec, toT(year, 12, 21), toT(year, 12, 22), 0, p));
    assert_streq(str, want[year - 1991][3]);
  }
}

void test_p153() {
  const double T = toT(1992, 10, 13) - toM(12, 0, 0);
  solution     S;
  char         str[MAX];

  sunecl(&S, T);
  sunequ(&S, T);

  snprinta(str, MAX, S.alpha);
  assert_streq(str, "     13.225208057429 (  13ʰ 13ᵐ 30.74901ˢ)");

  snprintd(str, MAX, S.delta);
  assert_streq(str, "     -7.783817469594 (-  7° 47′  1.74289″)");
}

void test_sunrst() {
  char str[MAX];

  const double T    = toT(2026, 10, 31);
  const double k[2] = {rad(+87.7845), rad(+41.8851)};

  double P;
  double N;

  sunrst(T, k, &P, &N);

  snprintT(str, MAX, P);
  assert_streq(str, "2026-10-30 22:47:44");
  snprintT(str, MAX, N);
  assert_streq(str, "2026-10-31 12:22:30");
}

void test_season() {
  char str[MAX];

  const int    Y = 2026;
  const double T = toT(Y, 8, 1);

  double M = 0;
  double J = 0;
  double S = 0;
  double D = 0;

  season(T, &M, &J, &S, &D);

  snprintT(str, MAX, M);
  assert_streq(str, "2026-03-20 14:47:05");
  snprintT(str, MAX, J);
  assert_streq(str, "2026-06-21 08:25:38");
  snprintT(str, MAX, S);
  assert_streq(str, "2026-09-23 00:06:21");
  snprintT(str, MAX, D);
  assert_streq(str, "2026-12-21 20:51:22");
}

void test_chart_h() {
  const double L   = rad(+87.7845);
  const double phi = rad(+41.8851);
  const double T   = toT(2026, 10, 31);
  const double D0  = toM(-12, 0, 0);
  const double D1  = toM(+12, 0, 0);
  const int    n   = 24 * 60;

  for (int i = 0; i <= n; i++) {
    const double D = D0 + (D1 - D0) * i / n;

    solution S;

    sunecl(&S, T + D);
    sunequ(&S, T + D);
    sunloc(&S, T + D, L, phi);

    printf("%f %.12f\n", 24.0 * D * 365250.0, deg(S.h));
  }
}

void test_chart_mar() {
  const double T0 = toT(2026, 1, 1);
  const double T1 = toT(2027, 1, 1);
  const int    n  = 365;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;

    solution S;
    sunecl(&S, T);

    printf("%f %f %f %f %f\n", (T - T0) * 365250.0,  //
           signedrad(S.lambda),                      //
           signedrad(S.lambda - M_PI / 2.0),         //
           signedrad(S.lambda - M_PI),               //
           signedrad(S.lambda - 3.0 * M_PI / 2.0));
  }
}

void test_chart_season() {
  const double L   = rad(+87.7845);
  const double phi = rad(+41.8851);
  const double T0  = toT(1000, 1, 1);
  const double T1  = toT(3000, 1, 1);
  const int    n   = 2000;

  for (int i = 0; i <= n; i++) {
    const double T = T0 + (T1 - T0) * i / n;

    double M = 0;
    double J = 0;
    double S = 0;
    double D = 0;

    season(T, &M, &J, &S, &D);

    printf("%f %.12f\n", T * 1000.0, M - T);
  }
}

void test_display() {
  struct state buf[ROWS][COLS];
  char         str[COLS + 1];
  time_t       epoch = 1791997200;

  clearall(buf);
  fill(epoch, buf);
  strrow(str, buf[1]);

  assert_streq(str, "Current WED OCT 14 2026 12 00 00");
}

int main(int argc, char** argv) {
  int c;

  while ((c = getopt(argc, argv, "p")) != -1) {
    switch (c) {
      case 'p':
        test_chart_mar();
        return 0;
    }
  }

  test_ex11ab();
  test_solequ();
  test_p153();
  test_sunrst();
  test_season();
  test_display();

  return 0;
}
