#ifndef CALC_H
#define CALC_H

#include <stdbool.h>

typedef double (*function)(double, const double*);
typedef bool (*predicate)(double, double);

typedef struct {
  void (*enter)(void);  // Enter critical section
  void (*leave)(void);  // Leave critical section
} mutex;

typedef struct {
  double x0;  // Current independant variable
  double y0;  // Current dependant variable
  double x1;  // Next independant variable
  double y1;  // Next dependant variable
} calculation;

void calccopy(calculation* c, mutex* m, calculation* o);
int  calcinit(calculation* c, mutex* m, function f, const double* k, double x0,
              double x1);
bool calctest(calculation* c, mutex* m, predicate p);
void calcstep(calculation* c, mutex* m, function f, const double* k);
void calcbin(calculation* c, mutex* m, function f, const double* k);

double calcget(calculation* c, mutex* m);
double calcy0(calculation* c, mutex* m);
double calcy1(calculation* c, mutex* m);

#endif
