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

bool   clk_working();
time_t clk_current();

void clk_init(void (*)(), void (*)(), bool (*)());
void clk_time(time_t time);
bool clk_work();
void clk_main(unit buf[ROWS][COLS]);

void clk_switch(bool);
void clk_select(int);
void clk_adjust(int);

#endif
