#ifndef ASTRO_H
#define ASTRO_H

#define rad(a) (M_PI * (a) / 180.0)
#define deg(a) (180.0 * (a) / M_PI)

typedef double (*function)(double, const double*);
typedef int (*predicate)(double, double);
typedef void (*procedure)(void);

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

typedef struct {
  procedure enter;  // Enter critical section
  procedure leave;  // Leave critical section
  double    x0;     // Current independant variable
  double    y0;     // Current dependant variable
  double    x1;     // Next independant variable
  double    y1;     // Next dependant variable
} calculation;

void sunecl(solution*, double, double);
void sunequ(solution*, double);
void sunloc(solution*, double, double, double);

void sunrst(double, double, const double*, double*, double*);
void season(double, double, double*, double*);
void colure(double, double, double*, double*, double*, double*);

void calccopy(calculation* c, calculation* o);
int calcinit(calculation* c, function f, const double* k, double x0, double x1);
int calctest(calculation* c, predicate p);
void   calcstep(calculation* c, function f, const double* k);
double calcget(calculation* c);

int  rst_init(calculation* c, const double* k, double T);
void rst_step(calculation* c, const double* k);

#define EQS_D (1.0 / 365250.0)
#define RST_D (30.0 / 365250.0 / 24.0 / 60.0)

double mar(double T, const double* unused);
double jun(double T, const double* unused);
double sep(double T, const double* unused);
double dec(double T, const double* unused);
double rst(double T, const double* location);

#endif
