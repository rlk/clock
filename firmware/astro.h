#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

typedef double (*function)(double);

double toT(int, int, int);
double toGMST(double);
double toGMST2(double);

struct solution {
  double beta;      // Ecliptical latitude
  double lambda;    // Ecliptical longitude
  double alpha;     // Right ascension
  double delta;     // Declination
  double epsilon;   // Obliquity
  double theta0;    // Greenwich apparent sidereal time
  double dpsi;      // Nutation in longitude
  double depsilon;  // Nutation in obliquity
};

void   sunecl(double, struct solution *);
void   sunequ(double, struct solution *);
void   sunloc(double, struct solution *);
double riset(double, double, double);

double zero(function, double, double, double);

double mar(double);
double jun(double);
double sep(double);
double dec(double);

#endif
