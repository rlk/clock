#ifndef ASTRO_H
#define ASTRO_H

typedef double (*function)(double);

extern int verbose;

double zero(function, double, double, double);

double toT(int, int, int);

double mar(double);
double jun(double);
double sep(double);
double dec(double);

void sunequ(double, double*, double*);

void sprintT(char*, double);

#endif
