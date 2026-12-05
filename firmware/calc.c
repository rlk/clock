#include "calc.h"

//------------------------------------------------------------------------------

void calccopy(calculation* c, mutex* m, calculation* o) {
  m->enter();
  c->x0 = o->x0;
  c->y0 = o->y0;
  c->x1 = o->x1;
  c->y1 = o->y1;
  m->leave();
}

int calcinit(calculation* c, mutex* m, function f, const double* k, double x0,
             double x1) {
  const double y0 = f(x0, k);
  const double y1 = f(x1, k);

  m->enter();
  c->x0 = x0;
  c->y0 = y0;
  c->x1 = x1;
  c->y1 = y1;
  m->leave();

  // if (y0 < 0) return (y1 > y0) ? +1 : -1;
  // if (y0 > 0) return (y1 > y0) ? -1 : +1;

  return 0;
}

bool calctest(calculation* c, mutex* m, predicate p) {
  m->enter();
  const double x0 = c->x0;
  const double x1 = c->x1;
  m->leave();

  return p(x0, x1);
}

void calcstep(calculation* c, mutex* m, function f, const double* k) {
  m->enter();
  const double x0 = c->x0;
  const double y0 = c->y0;
  const double x1 = c->x1;
  const double y1 = c->y1;
  m->leave();

  const double x2 = x1 - y1 * (x1 - x0) / (y1 - y0);
  const double y2 = f(x2, k);

  m->enter();
  c->x0 = x1;
  c->y0 = y1;
  c->x1 = x2;
  c->y1 = y2;
  m->leave();
}

void calcbin(calculation* c, mutex* m, function f, const double* k) {
  m->enter();
  const double x0 = c->x0;
  const double y0 = c->y0;
  const double x1 = c->x1;
  const double y1 = c->y1;
  m->leave();

  const double xm = (x0 + x1) / 2.0;
  const double ym = f(xm, k);

  m->enter();
  if ((y0 * ym) < 0.0) {
    c->x1 = xm;
    c->y1 = ym;
  } else {
    c->x0 = xm;
    c->y0 = ym;
  }
  m->leave();
}

double calcget(calculation* c, mutex* m) {
  m->enter();
  const double x1 = c->x1;
  m->leave();
  return x1;
}

double calcy0(calculation* c, mutex* m) {
  m->enter();
  const double y0 = c->y0;
  m->leave();
  return y0;
}

double calcy1(calculation* c, mutex* m) {
  m->enter();
  const double y1 = c->y1;
  m->leave();
  return y1;
}
