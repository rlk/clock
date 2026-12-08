#ifndef STATE_H
#define STATE_H

#include <calc.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <unit.h>

#define WORK_GO 1

double fromtime(time_t t);
time_t totime(double T);
bool   toofar(double A, double B);

void clk_init(void (*)(), void (*)(), bool (*)());
void clk_time(time_t time);           // set the time
void clk_work();                      // work thread
void clk_main(unit buf[ROWS][COLS]);  // main thread

void clk_switch(bool);  // flip the switch
void clk_select(int);   // rotate the select encoder
void clk_adjust(int);   // rotate the adjust encoder

#endif
