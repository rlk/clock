#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "const.h"

static int verbose = 0;

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

// Returns angle a in [0, 2 pi).
static double unsignedrad(double a) {
  const double b = fmod(a, 2.0 * M_PI);
  return b > 0.0 ? b : b + 2.0 * M_PI;
}

// Returns angle a in [-pi, pi).
static double signedrad(double a) {
  const double b = remainder(a, 2.0 * M_PI);
  if (b > +M_PI_2) return +M_PI - b;
  if (b < -M_PI_2) return -M_PI - b;
  return b;
}

// Returns atan2 in [0, 2 pi).
static double atans(double y, double x) {
  return unsignedrad(atan2(y, x));
}

void print3(const char* format, const char* label, double angle) {
  double a = angle;
  char   n = ' ';

  if (angle < 0) {
    a = -angle;
    n = '-';
  }

  int    d = (int) a;
  double r = (a - d) * 60.0;
  int    m = (int) r;
  double s = (r - m) * 60.0;

  printf(format, label, angle, n, d, m, s);
}

void printa(const char* label, double angle) {
  print3("%10s = %20.12f (%c%3d° %2d′ %8.5f″)\n", label, angle);
}

void printt(const char* label, double angle) {
  print3("%10s = %20.12f (%c%3dʰ %2dᵐ %8.5fˢ)\n", label, angle / 15.0);
}

void printk(const char* label, double value) {
  printf("%10s = %20.12f\n", label, value);
}

void printd(const char* label, int value) {
  printf("%10s = %7d\n", label, value);
}

// Format a Julian millenium to a string (by way of ISO C90).
void sprintT(char* str, double T) {
  time_t     t  = (time_t) round(T * 31557600000.0 + 946728000.0);
  struct tm* tm = gmtime(&t);

  sprintf(str, "%04d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900,
          tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
}

void vsop(double T, double prec, double* result) {
  double t[6];

  t[0] = 1;
  t[1] = T;
  t[2] = T * t[1];
  t[3] = T * t[2];
  t[4] = T * t[3];
  t[5] = T * t[4];

  memset(result, 0, 3 * sizeof(double));

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 6; j++) {
      double x = 0;

      const int o = vsop87d_ear_i[i][j][0];
      const int n = vsop87d_ear_i[i][j][1];

      for (int k = o; k < o + n; k++) {
        const double A = vsop87d_ear_k[k][0];
        const double B = vsop87d_ear_k[k][1];
        const double C = vsop87d_ear_k[k][2];

        x += A * cos(B + C * T);
      }
      result[i] += x * t[j];
    }
  }

  double L1 = result[0] - rad(13.97 * t[1]) - rad(0.031 * t[2]);
  double c1 = cos(L1);
  double s1 = sin(L1);

  result[0] += rad(-0.09033 / 3600.0);
  result[1] += rad(+0.03916 * (c1 - s1) / 3600.0);

  result[0] = unsignedrad(result[0]);
  result[1] = unsignedrad(result[1]);
}

void nutation(double T, double* pdeps, double* pdpsi) {
  double k[5];
  for (int i = 0; i < 5; i++) {
    k[i] = delaunay[i][3];
    k[i] = k[i] * T + delaunay[i][2];
    k[i] = k[i] * T + delaunay[i][1];
    k[i] = k[i] * T + delaunay[i][0];
  }

  double dpsi = 0.0;
  double deps = 0.0;

  for (int i = 0; i < 106; i++) {
    double arg = rad((iau1980_nutation[i][0] * k[0] +  //
                      iau1980_nutation[i][1] * k[1] +  //
                      iau1980_nutation[i][2] * k[2] +  //
                      iau1980_nutation[i][3] * k[3] +  //
                      iau1980_nutation[i][4] * k[4]) /
                     3600.0);

    double sink = iau1980_nutation[i][5] + 0.1 * iau1980_nutation[i][6] * T;
    double cosk = iau1980_nutation[i][7] + 0.1 * iau1980_nutation[i][8] * T;

    dpsi += sink * sin(arg);
    deps += cosk * cos(arg);
  }

  // Convert from 0.0001" to unsigned radians.
  *pdpsi = rad(dpsi / 3600.0 / 1e4);
  *pdeps = rad(deps / 3600.0 / 1e4);
}

double obliquity(double T) {
  return rad(23.4392911 +
             T * (-46.8150 + T * (-0.00059 + T * (0.001813))) / 3600.0);
}

// The location of the sun in the ecliptic coordinate system (in radians).
void sunecl(double T, double* plambda, double* pbeta, double* pepsilon) {
  double prec = 0;
  double ret[6];
  double epsilon0;
  double depsilon;
  double dpsi;

  // First guess at T
  vsop(T, prec, ret);

  const double tau = 0.0057755183 * ret[2];  // in days
  const double Tc  = T - tau / 365250.0;

  // Corrected guess due to light time (aberration correction)
  vsop(Tc, prec, ret);
  epsilon0 = obliquity(T * 10.0);

  nutation(T * 10.0, &depsilon, &dpsi);

  double sun = ret[0] + M_PI;

  *plambda  = unsignedrad(sun + dpsi);
  *pbeta    = signedrad(-ret[1]);
  *pepsilon = epsilon0 + depsilon;

  if (verbose) {
    printk("T", T);
    printk("prec", prec);
    printa("L", deg(ret[0]));
    printa("B", deg(ret[1]));
    printk("R", ret[2]);
    printa("sun", deg(sun));
    printa("epsilon0", deg(epsilon0));
    printa("depsilon", deg(depsilon));
    printa("dpsi", deg(dpsi));
    printa("lambda", deg(*plambda));
    printa("beta", deg(*pbeta));
    printa("epsilon", deg(*pepsilon));
  }
}

// The location of the sun in the equatorial coordinate system (in radians).
void sunequ(double T, double* palpha, double* pdelta) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  *palpha =
      atans(sin(lambda) * cos(epsilon) - tan(beta) * sin(epsilon), cos(lambda));
  *pdelta =
      asin(sin(beta) * cos(epsilon) + cos(beta) * sin(epsilon) * sin(lambda));

  if (verbose) {
    printt("alpha", deg(*palpha));
    printa("delta", deg(*pdelta));
  }
}

typedef double (*function)(double);

// Returns x such that |f(x, k)| <= p. x0 < x1 are initial guesses.
double zero(function f, double T0, double T1, double p) {
  double y0 = f(T0);
  double y1 = f(T1);

  while (T1 - T0 > 0 && p < fabs(y0)) {
    const double Tm = (T0 + T1) / 2.0;
    const double ym = f(Tm);

    if (y0 < 0 == ym < 0) {
      T0 = Tm;
      y0 = ym;
    } else {
      T1 = Tm;
      y1 = ym;
    }
  }
  return (T0 + T1) / 2.0;
}

double mar(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda);
}

double jun(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - M_PI / 2.0);
}

double sep(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - M_PI);
}

double dec(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - 3.0 * M_PI / 2.0);
}

// What the fuuuuu
double toT(int y, int m, int d) {
  return (((d + (153 * (m + 12 * ((14 - m) / 12) - 3) + 2) / 5 +
            365 * (y + 4800 - ((14 - m) / 12)) +
            (y + 4800 - ((14 - m) / 12)) / 4 -
            (y + 4800 - ((14 - m) / 12)) / 100 +
            (y + 4800 - ((14 - m) / 12)) / 400 - 32045) -
           0.5) -
          2451545.0) /
         365250.0;
}

#if 0
int main() {
  double mj;
  const char* spc = "\t";

  verbose = 0;
  for (int year = 1991; year <= 2000; year++) {
    char   marstr[64];
    char   junstr[64];
    char   sepstr[64];
    char   decstr[64];

    sprintT(marstr, zero(mar, toT(year, 3, 15), toT(year, 3, 25), 1e-11));
    sprintT(junstr, zero(jun, toT(year, 6, 15), toT(year, 6, 25), 1e-11));
    sprintT(sepstr, zero(sep, toT(year, 9, 15), toT(year, 9, 25), 1e-11));
    sprintT(decstr, zero(dec, toT(year, 12, 15), toT(year, 12, 25), 1e-11));

    printf("%s%s%s%s%s%s%s\n", marstr, spc, junstr, spc, sepstr, spc, decstr);
  }

  double alpha;
  double delta;

  verbose = 1;
  cal_mjd(10, 13, 1992, &mj);
  sunequ((mj - 36525.0) / 365250.0, &alpha, &delta);
  return 0;
}
#endif
