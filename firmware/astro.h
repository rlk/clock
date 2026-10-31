#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

typedef double (*function)(double);

double toT(int, int, int);
double toGMST(double);

struct solution {
  double beta;      // Ecliptical latitude
  double lambda;    // Ecliptical longitude
  double alpha;     // Right ascension
  double delta;     // Declination
  double epsilon;   // Obliquity
  double A;         // Azimuth
  double h;         // Altitude
  double theta0;    // Greenwich apparent sidereal time
  double dpsi;      // Nutation in longitude
  double depsilon;  // Nutation in obliquity
};

void   sunecl(struct solution*, double);
void   sunequ(struct solution*, double);
void   sunloc(struct solution*, double, double, double);

double zero(function, double, double, double);

double mar(double);
double jun(double);
double sep(double);
double dec(double);
double riset(double);

#endif
