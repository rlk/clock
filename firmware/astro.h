#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

double unsignedrad(double);
double signedrad(double);

double toT(int, int, double);
double toGMST(double);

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

void sunrst(double, double, const double*, double*, double*);
void season(double, double, double*, double*);
void colure(double, double, double*, double*, double*, double*);

#define HALF_DAY (0.5 / 365250.0)              // half day
#define EQS_D (1.0 / 365250.0)                 // one day
#define RST_D (30.0 / 365250.0 / 24.0 / 60.0)  // half hour

double mar(double T, const double* unused);
double jun(double T, const double* unused);
double sep(double T, const double* unused);
double dec(double T, const double* unused);
double rst(double T, const double* location);

#endif
