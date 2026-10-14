#include <assert.h>
#include <stdio.h>

#include "state.h"

void clearall(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      buf[r][c].dot = 0;
      buf[r][c].digit = ' ';
      buf[r][c].intensity = 3;
    }
  }
}

void putheader() {
  for (int c = 0; c < COLS; c++) {
    putchar('0' + c / 10);
  }
  putchar('\n');

  for (int c = 0; c < COLS; c++) {
    putchar('0' + c % 10);
  }
  putchar('\n');
}

void putdigits(struct state buf[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      putchar(buf[r][c].digit);
    }
    putchar('\n');
  }
}

int main() {
  struct state buf[ROWS][COLS];
  time_t clock = 1700000000;

  clearall(buf);

  fill(&clock, buf);

  putheader();
  putdigits(buf);

  return 0;
}
