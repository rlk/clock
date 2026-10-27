#include "astro.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "const.h"
#include "print.h"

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

// Returns a Julian millenium for a year, month, and day, at midnight.
double toT(int y, int m, int d) {
  const int    a = (14 - m) / 12;
  const int    b = m + 12 * a - 3;
  const int    c = y + 4800 - a;
  const double n =
      d + (153 * b + 2) / 5 + 365 * c + c / 4 - c / 100 + c / 400 - 32045;

  return ((n - 0.5) - 2451545.0) / 365250.0;
}

// Evaluates coefficient i of the VSOP87 theory at time T in Julian millenia.
static double vsop(double T, int i, double prec) {
  double t[6];

  t[0] = 1;
  t[1] = T;
  t[2] = T * t[1];
  t[3] = T * t[2];
  t[4] = T * t[3];
  t[5] = T * t[4];

  double result = 0;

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
    result += x * t[j];
  }
  return result;
}

// Returns the VSOP87 value R at time T in Julian millenia.
static double vsopr(double T, double prec) {
  return vsop(T, 2, prec);
}

// Returns the VSOP87 values L and B at time T in Julian millenia.
static void vsopp(double T, double prec, double* L, double *B) {
  *L = vsop(T, 0, prec);
  *B = vsop(T, 1, prec);

  double L1 = *L - rad(13.97 * T) - rad(0.031 * T * T);
  double c1 = cos(L1);
  double s1 = sin(L1);

  // FK5 correction
  *L += rad(-0.09033 / 3600.0);
  *B += rad(+0.03916 * (c1 - s1) / 3600.0);

  *L = unsignedrad(*L);
  *B = signedrad(*B);
}

// Returns the nutation at time T in Julian centuries.
static void nutation(double T, double* pdeps, double* pdpsi) {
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

// Returns the mean obliquity at time T in Julian centuries.
static double obliquity(double T) {
  return rad(23.4392911 +
             T * (-46.8150 + T * (-0.00059 + T * (0.001813))) / 3600.0);
}

// The location of the sun in the ecliptic coordinate system (in radians).
void sunecl(double T, double* plambda, double* pbeta, double* pepsilon) {
  const double prec = 0;

  // Calculate the distance to the sun at time T.
  const double R = vsopr(T, prec);

  // Calculate when the light left the sun.
  const double S = T - (0.0057755183 * R) / 365250.0;

  // Calculate the apparent solar position.
  double L;
  double B;
  vsopp(S, prec, &L, &B);

  // Calculate the nutation correction.
  double depsilon;
  double dpsi;
  nutation(T * 10.0, &depsilon, &dpsi);

  // Precalculate the mean obliquity.
  const double epsilon0 = obliquity(T * 10.0);

  // Calculate the corrected location and obliquity.
  *plambda  = unsignedrad(L + M_PI + dpsi);
  *pbeta    = signedrad(-B);
  *pepsilon = epsilon0 + depsilon;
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
}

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

// Returns 0 when T is a March equinox.
double mar(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda);
}

// Returns 0 when T is a June solstice.
double jun(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - M_PI / 2.0);
}

// Return 0 when T is a September equinox.
double sep(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - M_PI);
}

// Returns 0 when T is a December solstice.
double dec(double T) {
  double lambda;
  double beta;
  double epsilon;

  sunecl(T, &lambda, &beta, &epsilon);

  return signedrad(lambda - 3.0 * M_PI / 2.0);
}
