#include "state.h"

static int counter = 0;
static int offset = 0;
static bool toggle = false;

void fill(time_t now, struct state buffer[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            const int x = (((r + c + counter) % 32) + 32) % 32;

            buffer[r][c].dot = 0;
            buffer[r][c].digit = x > 25 ? 0x20 : 0x41 + x + offset;
            buffer[r][c].intensity = 3;
        }
    }
    counter++;
}

void switched(bool b)
{
  toggle = b;
}

void selected(int d)
{
}

void adjusted(int d)
{
  offset += d;
}
