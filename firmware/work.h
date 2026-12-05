#ifndef STATE_H
#define STATE_H

#include <calc.h>
#include <stdbool.h>
#include <time.h>
#include <unit.h>

double fromtime(time_t t);
time_t totime(double T);
bool   toofar(double A, double B);
bool   onesec(double A, double B);

void clktime(mutex*, time_t time);           // set the time
bool clkwork(mutex*);                        // work thread
void clkmain(mutex*, unit buf[ROWS][COLS]);  // main thread

void clkswitch(mutex*, bool);  // flip the switch
void clkselect(mutex*, int);   // rotate the select encoder
void clkadjust(mutex*, int);   // rotate the adjust encoder

#endif
