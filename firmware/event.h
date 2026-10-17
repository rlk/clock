#ifndef EVENT_H
#define EVENT_H

#include <stdbool.h>
#include <time.h>

bool sunriseset(time_t, double, double, time_t*, time_t*);

void season(time_t, time_t*, const char**, time_t*, const char**);

#endif
