#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

#define SUN_STD_ALT rad(-0.8333)  // (p.98)

typedef double (*function)(double, const double*);

double unsignedrad(double);
double signedrad(double);

double toT(int, int, int);
double toM(int, int, int);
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

void sunecl(solution*, double);
void sunequ(solution*, double);
void sunloc(solution*, double, double, double);

double bisect(function, double, double, const double*, double);
double secant(function, double, double, const double*, double);

double mar(double, const double*);
double jun(double, const double*);
double sep(double, const double*);
double dec(double, const double*);

void sunrst(double, const double*, double*, double*);
void season(double, double*, double*, double*, double*);

#endif
