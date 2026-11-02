#include <math.h>
#include <stdio.h>
#include <time.h>

// Format an angle (in degrees) as three components.
void snprint3(char* str, size_t size, const char* format, double angle) {
  double a = angle;
  char   n = ' ';

  if (angle < 0) {
    a = -angle;
    n = '-';
  }

  int    d = (int) a;
  double r = (a - d) * 60.0;
  int    m = (int) r;
  double s = (r - m) * 60.0;

  snprintf(str, size, format, angle, n, d, m, s);
}

// Format an angle (in radians) as HMS to a string.
void snprinta(char* str, size_t size, double angle) {
  snprint3(str, size, "%20.12f (%c%3dʰ %2dᵐ %8.5fˢ)", 180 * angle / M_PI / 15);
}

// Format an angle (in radians) as DMS to a string.
void snprintd(char* str, size_t size, double angle) {
  snprint3(str, size, "%20.12f (%c%3d° %2d′ %8.5f″)", 180 * angle / M_PI);
}

// Format a Julian millenium to a string (by way of ISO C90).
void snprintT(char* str, size_t size, double T) {
  time_t     t  = (time_t) round(T * 31557600000.0 + 946728000.0);
  struct tm* tm = gmtime(&t);

  snprintf(str, size, "%04d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900,
           tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
}

#if 0
void printa(const char* label, double angle) {
  print3("%10s = %20.12f (%c%3d° %2d′ %8.5f″)\n", label, angle);
}

void printt(const char* label, double angle) {
  print3("%10s = %20.12f (%c%3dʰ %2dᵐ %8.5fˢ)\n", label, angle / 15.0);
}

void printk(const char* label, double value) {
  printf("%10s = %20.12f\n", label, value);
}

void printd(const char* label, int value) {
  printf("%10s = %7d\n", label, value);
}
#endif
