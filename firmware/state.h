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

void fill(const time_t *now, struct state buffer[ROWS][COLS]);
void switched(bool);
void selected(int);
void adjusted(int);

#endif
