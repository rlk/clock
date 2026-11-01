#include <assert.h>
#include <math.h>
#include <state.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static double rad(double d) {
  return d * M_PI / 180.0;
}
static double deg(double r) {
  return r * 180.0 / M_PI;
}

static double ndeg(double d) {
  return d < 0 ? ndeg(d + 360.0) : fmod(d, 360.0);
}

static double epochtojd(time_t epoch) {
  return ((double) epoch / 86400.0) + 2440587.5;
}

static time_t jdtoepoch(double jd) {
  return (time_t) ((jd - 2440587.5) * 86400.0);
}

// Julian Day for a given Gregorian calendar date
static double f_jd(int y, int m, int d) {
  if (m <= 2) return f_jd(y - 1, m + 12, d);

  const int A = y / 100;
  const int B = 2 - A + A / 4;
  return floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + B - 1524.5;
}

// Julian century for a given Julian Day (24.1)
static double f_T(double jd) {
  return (jd - 2451545.0) / 36525.0;
}

// Sun's geometric mean longitude in degrees (24.2)
static double f_L0(double T) {
  return ndeg(280.46645 + (36000.76983 + 0.0003032 * T) * T);
}

// Sun's geometric mean anomaly in degrees (24.3)
static double f_M(double T) {
  return ndeg(357.52910 + (35999.05030 - (0.0001559 - 0.00000048 * T) * T) * T);
}

// Earth's orbital eccentricity (24.4)
static double f_e(double T) {
  return 0.016708617 - (0.00042037 - 0.0000001236 * T) * T;
}

// Sun's equation of center (Kepler correction factor) in degrees (p.152)
static double f_C(double T, double M) {
  return (1.914600 - (0.004817 - 0.000014 * T) * T) * sin(rad(M)) +
         (0.019993 - 0.000101 * T) * sin(rad(M * 2.0)) +
         0.000290 * sin(rad(M * 3.0));
}

// Sun's true longitude in degrees (p.152)
static double f_sun(double L0, double C) {
  return ndeg(L0 + C);
}

// Sun's apparent longitude in degrees (p.152)
static double f_lambda(double T, double L0, double C) {
  const double Omega = 125.04 - 1934.136 * T;
  return f_sun(L0, C) - 0.00569 - 0.00478 * sin(rad(Omega));
}

// Earth's axial tilt / Obliquity of the ecliptic (degrees)
static double f_epsilon(double T) {
  const double Omega = 125.04 - 1934.136 * T;
  return 23.439291 - (0.0130042 - (0.00000016 + 0.000000504 * T) * T) * T +
         0.00256 * cos(rad(Omega));
}

// Sun's declination (degrees)
static double f_delta(double epsilon, double lambda) {
  return deg(asin(sin(rad(epsilon)) * sin(rad(lambda))));
}

// Equation of time (discrepancy between sundial time and clock time)
static double f_eot(double T, double L0, double M, double epsilon) {
  const double e = f_e(T);
  const double y = pow(tan(rad(epsilon) / 2.0), 2.0);

  return 4.0 * deg(y * sin(2.0 * rad(L0))                             //
                   - 2.00 * e * sin(rad(M))                           //
                   + 4.00 * e * y * sin(rad(M)) * cos(2.0 * rad(L0))  //
                   - 0.50 * y * y * sin(4.0 * rad(L0))                //
                   - 1.25 * e * e * sin(2.0 * rad(M)));
}

// Cosine of the solar hour angle.
static double f_cos_omega0(double latitude, double delta) {
  const double h0 = -0.833;
  return (sin(rad(h0)) - sin(rad(latitude)) * sin(rad(delta))) /
         (cos(rad(latitude)) * cos(rad(delta)));
}

// Find sunrise and sunset on the day of the given epoch
bool sunriseset(time_t epoch, double latitude, double longitude,
                time_t* sunrise, time_t* sunset) {
  const double midnight = epoch - epoch % 86400;
  const double jd       = 2440587.5 + midnight / 86400.0;

  double transit = 720.0;
  double omega0;

  for (int step = 0; step < 2; step++) {
    const double T          = f_T(jd + transit / 1440.0);
    const double L0         = f_L0(T);
    const double M          = f_M(T);
    const double C          = f_C(T, M);
    const double lambda     = f_lambda(T, L0, C);
    const double epsilon    = f_epsilon(T);
    const double delta      = f_delta(epsilon, lambda);
    const double eot        = f_eot(T, L0, M, epsilon);
    const double cos_omega0 = f_cos_omega0(latitude, delta);

    if (cos_omega0 < -1 || cos_omega0 > 1) return false;

    transit = 720.0 - 4.0 * longitude - eot;
    omega0  = deg(acos(cos_omega0));
  }

  *sunrise = (time_t) (midnight + (transit - 4.0 * omega0) * 60.0);
  *sunset  = (time_t) (midnight + (transit + 4.0 * omega0) * 60.0);
  return true;
}

// Find a solar longitude event (equinox / solstice)
static double find_longitude(double jd, double target) {
  for (int step = 0; step < 5; step++) {
    const double T      = f_T(jd);
    const double L0     = f_L0(T);
    const double M      = f_M(T);
    const double C      = f_C(T, M);
    const double lambda = f_lambda(T, L0, C);

    double diff = target - lambda;
    if (diff > +180.0) diff -= 360.0;
    if (diff < -180.0) diff += 360.0;

    jd += diff / 0.985647;
  }
  return jd;
}

// Find equinox and solstice nearest the given epoch
static void season(time_t epoch,                               //
            time_t* prev_time, const char** prev_name,  //
            time_t* next_time, const char** next_name) {
  static const double longitude[6] = {270.0, 0.0, 90.0, 180.0, 270.0, 0.0};
  static const char* name[6]       = {"Winter", "Spring", "Summer",
                                      "Autumn", "Winter", "Spring"};

  const double jd = epochtojd(epoch);
  struct tm* gmt  = gmtime(&epoch);

  const double guess[6] = {
      f_jd(gmt->tm_year + 1899, 12, 21),  //
      f_jd(gmt->tm_year + 1900, 3, 20),   //
      f_jd(gmt->tm_year + 1900, 6, 21),   //
      f_jd(gmt->tm_year + 1900, 9, 22),   //
      f_jd(gmt->tm_year + 1900, 12, 21),  //
      f_jd(gmt->tm_year + 1901, 3, 20)    //
  };

  double next_diff = +1e15;
  double prev_diff = -1e15;

  for (int i = 0; i < 6; i++) {
    double diff_jd = find_longitude(guess[i], longitude[i]);
    double diff    = diff_jd - jd;

    if (diff > 0 && diff < next_diff) {
      next_diff  = diff;
      *next_name = name[i];
      *next_time = jdtoepoch(diff_jd);
    }
    if (diff < 0 && diff > prev_diff) {
      prev_diff  = diff;
      *prev_name = name[i];
      *prev_time = jdtoepoch(diff_jd);
    }
  }
}
