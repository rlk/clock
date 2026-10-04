#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/sync.h"

#include "parallel.pio.h"

// PIN 0 is UART0 TX
// PIN 1 is UART0 RX
#define D0_PIN 2
#define D1_PIN 3
#define D2_PIN 4
#define D3_PIN 5
#define D4_PIN 6
#define D5_PIN 7
#define D6_PIN 8
#define D7_PIN 9
#define D8_PIN 10
#define D9_PIN 11
#define DA_PIN 12
#define DB_PIN 13
#define CS_PIN 14
#define CLK_PIN 15
#define LED_PIN PICO_DEFAULT_LED_PIN

#define TICK_DELAY 100000 // tick delay in microseconds

//------------------------------------------------------------------------------

struct map
{
    unsigned int pin : 6;
    unsigned int row : 2;
    unsigned int col : 5;
};

struct state
{
    unsigned int dot : 1;
    unsigned int digit : 7;
    unsigned int intensity : 4;
};

#define DIGITS 8 // digits per display
#define BITS 16  // bits per word
#define ROWS 3   // number of display rows
#define COLS 32  // number of display columns
#define MAXD 12  // number of data lines
#define ARGS 16  // number of output words

static const struct map bufmap[] = {
    {D0_PIN, 0, 0},
    {D1_PIN, 0, 8},
    {D2_PIN, 0, 16},
    {D3_PIN, 0, 24},
    {D4_PIN, 1, 0},
    {D5_PIN, 1, 8},
    {D6_PIN, 1, 16},
    {D7_PIN, 1, 24},
    {D8_PIN, 2, 0},
    {D9_PIN, 2, 8},
    {DA_PIN, 2, 16},
    {DB_PIN, 2, 24},
};

static struct state buffer[ROWS][COLS];

static uint16_t command[MAXD][ARGS];
static int commands;

static uint sm;

static repeating_timer_t tick_timer;

//------------------------------------------------------------------------------

void pio_put()
{
    uint32_t data[ARGS][BITS];

    memset(data, 0, sizeof(data));

    for (int i = 0; i < commands; i++)
    {
        for (int b = 0; b < BITS; b++)
        {
            for (int d = 0; d < MAXD; d++)
            {
                data[i][BITS - b - 1] |= ((command[d][i] >> b) & 1) << d;
            }
        }
    }
    for (int i = 0; i < commands; i++)
    {
        for (int b = 0; b < BITS; b++)
        {
            pio_sm_put_blocking(pio0, sm, data[i][b]);
        }
    }
}

static int counter = 0;

bool tick(repeating_timer_t *timer)
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            const int x = (r + c + counter) % 32;

            buffer[r][c].dot = 0;
            buffer[r][c].digit = x > 25 ? 0x20 : 0x41 + x;
            buffer[r][c].intensity = 3;
        }
    }
    counter += 1;

    for (int d = 0; d < MAXD; d++)
    {
        int n = 0;

        command[d][n++] = 0x0401;
        command[d][n++] = 0x0CFF;
        command[d][n++] = 0x0203;

        for (int i = 0; i < DIGITS; i++)
        {
            const int r = bufmap[d].row;
            const int c = bufmap[d].col + i;

            command[d][n++] = 0x2000 | (i << 8) | buffer[r][c].digit;
        }
        commands = n;
    }

    pio_put();

    return true;
}

//------------------------------------------------------------------------------

bool init()
{
    memset(&tick_timer, 0, sizeof(repeating_timer_t));

    sm = pio_claim_unused_sm(pio0, true);

    uint offset = pio_add_program(pio0, &parallel_program);
    float mhz = 0.5f * (float)clock_get_hz(clk_sys) / 1000000.0f;

    parallel_program_init(pio0, sm, offset, mhz, D0_PIN, CS_PIN, CLK_PIN);

    bi_decl(bi_1pin_with_name(D0_PIN, "D0"));
    bi_decl(bi_1pin_with_name(D1_PIN, "D1"));
    bi_decl(bi_1pin_with_name(D2_PIN, "D2"));
    bi_decl(bi_1pin_with_name(D3_PIN, "D3"));
    bi_decl(bi_1pin_with_name(D4_PIN, "D4"));
    bi_decl(bi_1pin_with_name(D5_PIN, "D5"));
    bi_decl(bi_1pin_with_name(D6_PIN, "D6"));
    bi_decl(bi_1pin_with_name(D7_PIN, "D7"));
    bi_decl(bi_1pin_with_name(D8_PIN, "D8"));
    bi_decl(bi_1pin_with_name(D9_PIN, "D9"));
    bi_decl(bi_1pin_with_name(DA_PIN, "DA"));
    bi_decl(bi_1pin_with_name(DB_PIN, "DB"));
    bi_decl(bi_1pin_with_name(CS_PIN, "CS"));
    bi_decl(bi_1pin_with_name(CLK_PIN, "CLK"));
    bi_decl(bi_1pin_with_name(LED_PIN, "LED"));

    add_repeating_timer_us(-TICK_DELAY, tick, NULL, &tick_timer);

    return true;
}

int main()
{
    stdio_init_all();

    if (init())
    {
        while (true)
        {
            __wfi();
        }
    }
}
