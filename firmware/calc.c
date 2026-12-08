#include "calc.h"

#include <assert.h>

void calc_copy(calculation* c, calculation* o) {
  c->x0 = o->x0;
  c->y0 = o->y0;
  c->x1 = o->x1;
  c->y1 = o->y1;
}

void calc_init(calculation* c, function f, const double* k, double x0,
               double x1) {
  c->x0 = x0;
  c->y0 = f(x0, k);
  c->x1 = x1;
  c->y1 = (x0 == x1) ? c->y0 : f(x1, k);

  // assert((x0 == x1) || ((c->y0 > 0) != (c->y1 > 0)));
}

bool calc_test(calculation* c, predicate p) {
  return p(c->x0, c->x1);
}

void calc_step(calculation* c, function f, const double* k) {
  const double xm = (c->x0 + c->x1) / 2.0;
  const double ym = f(xm, k);

  if ((c->y0 * ym) < 0.0) {
    c->x1 = xm;
    c->y1 = ym;
  } else {
    c->x0 = xm;
    c->y0 = ym;
  }
}

double calc_value(calculation* c) {
  return (c->x0 + c->x1) / 2.0;
}
