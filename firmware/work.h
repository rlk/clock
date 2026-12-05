#ifndef STATE_H
#define STATE_H

#include <calc.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <unit.h>

typedef struct {
  void (*enter)(void);  // Enter critical section
  void (*leave)(void);  // Leave critical section
} mutex;

#define WORK_GO 1

double fromtime(time_t t);
time_t totime(double T);
bool   toofar(double A, double B);
bool   onesec(double A, double B);

void clk_time(mutex*, time_t time);           // set the time
void clk_work(mutex*, uint32_t token);        // work thread
void clk_main(mutex*, unit buf[ROWS][COLS]);  // main thread

void clk_switch(mutex*, bool);  // flip the switch
void clk_select(mutex*, int);   // rotate the select encoder
void clk_adjust(mutex*, int);   // rotate the adjust encoder

#endif
