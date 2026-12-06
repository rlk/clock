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

// Format a time value (in seconds since the Unix epoch) to a string.
void snprintt(char* str, size_t size, time_t t) {
  struct tm* tm = gmtime(&t);
  strftime(str, size, "%F %T %Z", tm);
}

// Format a Julian millenium to a string.
void snprintT(char* str, size_t size, double T) {
  const double U = T * 31557600000.0 + 946728000.0;
  const double V = round(U);
  // printf("%.5f %.5f\n", U, V);
  // snprintt(str, size, (time_t) V);
  snprintt(str, size, (time_t) round(T * 31557600000.0 + 946728000.0));
}
