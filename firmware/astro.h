#ifndef ASTRO_H
#define ASTRO_H

typedef double (*function)(double);

double toT(int, int, int);

void sunecl(double, double*, double*, double*);
void sunequ(double, double*, double*);

double zero(function, double, double, double);

double mar(double);
double jun(double);
double sep(double);
double dec(double);

#endif
