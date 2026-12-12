#ifndef UNIT_H
#define UNIT_H

#include <stdint.h>
#include <time.h>

#define ROWS 3
#define COLS 32

typedef struct {
  unsigned int dot : 1;
  unsigned int digit : 7;
  unsigned int intensity : 4;
} unit;

void unitclr(unit buf[ROWS][COLS]);

void unitbin(unit*, uint32_t);
void unitdec(unit*, int, int);
void unitstr(unit*, const char*);

void unittime(unit*, time_t);
void unititem(unit*, int, int);

void unitdigs(unit*, char*);
void unitdots(unit*, char*);
void unitints(unit*, char*);

#endif
