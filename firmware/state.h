#ifndef STATE_H
#define STATE_H

#include <stdbool.h>
#include <time.h>

#define ROWS 3
#define COLS 32

struct state
{
    unsigned int dot : 1;
    unsigned int digit : 7;
    unsigned int intensity : 4;
};

void state_digits(struct state *, char*);
void state_dots(struct state *, char*);

void state_fill(struct state buf[ROWS][COLS], time_t time);
void state_clear(struct state buf[ROWS][COLS]);

void switched(bool);
void selected(int);
void adjusted(int);

#endif
