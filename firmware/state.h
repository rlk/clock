#ifndef STATE_H
#define STATE_H

#include <astro.h>
#include <calc.h>
#include <stdbool.h>
#include <time.h>

#define ROWS 3
#define COLS 32

typedef struct {
  unsigned int dot : 1;
  unsigned int digit : 7;
  unsigned int intensity : 4;
} state;

void state_digits(state *, char*);
void state_dots(state*, char*);

void state_main(mutex *, state buf[ROWS][COLS], time_t time);
void state_work(mutex *);

void state_clear(state buf[ROWS][COLS]);

void switched(bool);
void selected(int);
void adjusted(int);

#endif
