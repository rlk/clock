#ifndef CALC_H
#define CALC_H

#include <stdbool.h>

typedef double (*function)(double, const double*);
typedef bool (*predicate)(double, double);

typedef struct {
  double x0;  // Current independant variable
  double y0;  // Current dependant variable
  double x1;  // Next independant variable
  double y1;  // Next dependant variable
} calculation;

void calc_copy(calculation*, calculation*);
void calc_init(calculation*, function, const double*, double, double);
bool calc_test(calculation*, predicate);
void calc_step(calculation*, function, const double*);
double calc_value(calculation*);

#endif
