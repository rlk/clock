#include <stdbool.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/sync.h"

typedef uint16_t word;


bool init()
{
  return true;
}

int main()
{
    if (init())
    {
        while (true)
        {
            __wfi();
        }
    }
}
