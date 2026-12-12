#ifndef SET_H
#define SET_H

// Arbitrarily selected default configuration for each of 24 timezones.
// These account for the fact that the Pico SDK has no timezone database.
static const char* const timezones[24] = {
    "SST11",                            // UTC-11: Pacific/Pago_Pago
    "HST10",                            // UTC-10: Pacific/Honolulu
    "AKST9AKDT,M3.2.0,M11.1.0",         // UTC-09: America/Anchorage
    "PST8PDT,M3.2.0,M11.1.0",           // UTC-08: America/Los_Angeles
    "MST7MDT,M3.2.0,M11.1.0",           // UTC-07: America/Denver
    "CST6CDT,M3.2.0,M11.1.0",           // UTC-06: America/Chicago
    "EST5EDT,M3.2.0,M11.1.0",           // UTC-05: America/New_York
    "<-04>4<-03>,M9.1.6/24,M4.1.6/24",  // UTC-04: America/Santiago
    "<-03>3",                           // UTC-03: America/Sao_Paulo
    "<-02>2",                           // UTC-02: Atlantic/South_Georgia
    "<-01>1<-00>,M3.5.0/0,M10.5.0/0",   // UTC-01: Atlantic/Azores
    "GMT0BST,M3.5.0/1,M10.5.0/2",       // UTC+00: Europe/London
    "CET-1CEST,M3.5.0,M10.5.0/3",       // UTC+01: Europe/Berlin
    "EET-2EEST,M3.5.0/3,M10.5.0/4",     // UTC+02: Europe/Athens
    "MSK-3",                            // UTC+03: Europe/Moscow
    "<+04>-4",                          // UTC+04: Asia/Dubai
    "PKT-5",                            // UTC+05: Asia/Karachi
    "<+06>-6",                          // UTC+06: Asia/Dhaka
    "<+07>-7",                          // UTC+07: Asia/Bangkok
    "CST-8",                            // UTC+08: Asia/Shanghai
    "JST-9",                            // UTC+09: Asia/Tokyo
    "AEST-10AEDT,M10.1.0,M4.1.0/3",     // UTC+10: Australia/Sydney
    "<+11>-11",                         // UTC+11: Pacific/Noumea
    "NZST-12NZDT,M9.5.0,M4.1.0/3"       // UTC+12: Pacific/Auckland
};

enum {
  T_SECOND = 0,
  T_MINUTE,
  T_HOUR,
  T_DAY,
  T_MONTH,
  T_YEAR,
  T_TIMEZONE,
  T_LATITUDE,
  T_LONGITUDE,
  T_COUNT
};

void set_init();
void set_add(int, int);

#endif
