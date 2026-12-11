#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

double unsignedrad(double);
double signedrad(double);

double toT(int, int, double);
double toGMST(double);

#define YEARS (1.0 / 1000.0)
#define DAYS (1.0 / 365250.0)
#define HOURS (DAYS / 24.0)
#define MINUTES (HOURS / 60.0)
#define SECONDS (MINUTES / 60.0)

typedef struct {
  double dpsi;      // Nutation in longitude
  double depsilon;  // Nutation in obliquity
  double lambda;    // Ecliptical longitude
  double beta;      // Ecliptical latitude
  double alpha;     // Right ascension
  double delta;     // Declination
  double epsilon;   // Obliquity
  double A;         // Azimuth
  double h;         // Altitude
  double theta0;    // Greenwich apparent sidereal time
  double H;         // Local hour angle
} solution;

void sunecl(solution*, double, double);
void sunequ(solution*, double);
void sunloc(solution*, double, double, double);
void sunall(solution*, double, double, double, double);

double mar(double T, const double* unused);
double jun(double T, const double* unused);
double sep(double T, const double* unused);
double dec(double T, const double* unused);
double alt(double T, const double* location);
double ang(double T, const double* location);

#endif
