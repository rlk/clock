#ifndef STATE_H
#define STATE_H

#include <astro.h>
#include <calc.h>
#include <stdbool.h>
#include <time.h>

#define ROWS 3
#define COLS 32

double fromtime(time_t t);
time_t totime(double T);
int    toofar(double A, double B);
int    onesec(double A, double B);

typedef struct {
  unsigned int dot : 1;
  unsigned int digit : 7;
  unsigned int intensity : 4;
} state;

void state_digits(state*, char*);
void state_dots(state*, char*);

void state_main(mutex*, state buf[ROWS][COLS], time_t time);
void state_work(mutex*);

void state_clear(state buf[ROWS][COLS]);

void state_switch(mutex*, bool);
void state_select(mutex*, int);
void state_adjust(mutex*, int);

#endif
