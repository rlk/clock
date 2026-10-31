#include "astro.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "const.h"
#include "print.h"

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

// Returns the Julian millenium for a year, month, and day, at midnight.
double toT(int y, int m, int d) {
  const int    a = (14 - m) / 12;
  const int    b = m + 12 * a - 3;
  const int    c = y + 4800 - a;
  const double n =
      d + (153 * b + 2) / 5 + 365 * c + c / 4 - c / 100 + c / 400 - 32045;

  return ((n - 0.5) - 2451545.0) / 365250.0;
}

// Returns the Greenwich mean sidereal time for a given Julian millenium.
double toGMST(double T) {
  const double U = T * 10;
  return unsignedrad(rad(280.46061837 +            //
                         U * (13185000.77005374 +  //
                              U * (0.000387933 -   //
                                   U * (0.0000000258331180)))));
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
static void vsopp(double T, double prec, double* L, double* B) {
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

// Returns the mean obliquity at time T in Julian centuries.
static double obliquity(double T) {
  return rad(23.4392911 +
             T * (-46.8150 + T * (-0.00059 + T * (0.001813))) / 3600.0);
}

// Returns the nutation at time T in Julian centuries.
static void nutation(struct solution* S, double T) {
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
  S->dpsi     = rad(dpsi / 3600.0 / 1e4);
  S->depsilon = rad(deps / 3600.0 / 1e4);
}

// The location of the sun in the ecliptic coordinate system (in radians).
void sunecl(struct solution* S, double T) {
  const double prec = 0;

  // Calculate the distance to the sun at time T.
  const double R = vsopr(T, prec);

  // Calculate when the light left the sun.
  const double U = T - (0.0057755183 * R) / 365250.0;

  // Calculate the apparent solar position.
  double L;
  double B;
  vsopp(U, prec, &L, &B);

  // Calculate the nutation correction.
  nutation(S, T * 10.0);

  // Precalculate the mean obliquity.
  const double epsilon0 = obliquity(T * 10.0);

  // Calculate the corrected location and obliquity.
  S->lambda  = unsignedrad(L + M_PI + S->dpsi);
  S->beta    = signedrad(-B);
  S->epsilon = epsilon0 + S->depsilon;
}

// The location of the sun in the equatorial coordinate system (in radians).
void sunequ(struct solution* S, double T) {
  sunecl(S, T);

  S->alpha =
      atans(sin(S->lambda) * cos(S->epsilon) - tan(S->beta) * sin(S->epsilon),
            cos(S->lambda));
  S->delta = asin(sin(S->beta) * cos(S->epsilon) +
                  cos(S->beta) * sin(S->epsilon) * sin(S->lambda));
}

void sunloc(struct solution* S, double T, double L, double phi) {
  sunequ(S, T);

  // Calculate the apprent sidereal time at Greenwich.
  S->theta0 = toGMST(T) + S->dpsi * cos(S->epsilon);

  // Calculate the local hour angle.
  const double H = S->theta0 - L - S->alpha;  // (p.88)

  // (12.5)
  S->A = atan2(sin(H), sin(H) / (cos(H) * sin(phi) - tan(S->delta) * cos(phi)));
  // (12.6)
  S->h = asin(sin(phi) * sin(S->delta) + cos(phi) * cos(S->delta) * cos(H));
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
  struct solution S;
  sunecl(&S, T);

  return signedrad(S.lambda);
}

// Returns 0 when T is a June solstice.
double jun(double T) {
  struct solution S;
  sunecl(&S, T);

  return signedrad(S.lambda - M_PI / 2.0);
}

// Return 0 when T is a September equinox.
double sep(double T) {
  struct solution S;
  sunecl(&S, T);

  return signedrad(S.lambda - M_PI);
}

// Returns 0 when T is a December solstice.
double dec(double T) {
  struct solution S;
  sunecl(&S, T);

  return signedrad(S.lambda - 3.0 * M_PI / 2.0);
}

//
double riset(double T) {
  const double L   = rad(+87.7845);
  const double phi = rad(+41.8851);

  struct solution S;

  sunloc(&S, T, L, phi);

  return S.h - rad(-0.8333);
}
