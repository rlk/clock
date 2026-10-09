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

#define DEVICES 12 // number of display devices
#define DIGITS 8   // number of digits per device
#define ROWS 3     // number of digit rows
#define COLS 32    // number of digit columns
#define BITS 16    // number of bits per command
#define MAXC 16    // maximum number of commands

#define TX0_PIN 2
#define TX1_PIN 3
#define TX2_PIN 4
#define TX3_PIN 5
#define TX4_PIN 6
#define TX5_PIN 7
#define TX6_PIN 8
#define TX7_PIN 9
#define TX8_PIN 10
#define TX9_PIN 11
#define TXA_PIN 12
#define TXB_PIN 13
#define CS0_PIN 14
#define CS1_PIN 15
#define CS2_PIN 16
#define CK0_PIN 17
#define CK1_PIN 18
#define CK2_PIN 19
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

static const struct map bufmap[] = {
    {TX0_PIN, 0, 0},
    {TX1_PIN, 0, 8},
    {TX2_PIN, 0, 16},
    {TX3_PIN, 0, 24},
    {TX4_PIN, 1, 0},
    {TX5_PIN, 1, 8},
    {TX6_PIN, 1, 16},
    {TX7_PIN, 1, 24},
    {TX8_PIN, 2, 0},
    {TX9_PIN, 2, 8},
    {TXA_PIN, 2, 16},
    {TXB_PIN, 2, 24},
};

static struct state buffer[ROWS][COLS];
static uint16_t command[DEVICES][MAXC];
static int commands;

static uint sm;

static repeating_timer_t tick_timer;

//------------------------------------------------------------------------------

void pio_put()
{
    uint32_t data[MAXC][BITS];

    memset(data, 0, sizeof(data));

    for (int i = 0; i < commands; i++)
    {
        for (int b = 0; b < BITS; b++)
        {
            for (int d = 0; d < DEVICES; d++)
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

    for (int d = 0; d < DEVICES; d++)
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

    parallel_program_init(pio0, sm, offset, mhz, TX0_PIN, CS0_PIN, CK0_PIN);

    bi_decl(bi_1pin_with_name(TX0_PIN, "TX0"));
    bi_decl(bi_1pin_with_name(TX1_PIN, "TX1"));
    bi_decl(bi_1pin_with_name(TX2_PIN, "TX2"));
    bi_decl(bi_1pin_with_name(TX3_PIN, "TX3"));
    bi_decl(bi_1pin_with_name(TX4_PIN, "TX4"));
    bi_decl(bi_1pin_with_name(TX5_PIN, "TX5"));
    bi_decl(bi_1pin_with_name(TX6_PIN, "TX6"));
    bi_decl(bi_1pin_with_name(TX7_PIN, "TX7"));
    bi_decl(bi_1pin_with_name(TX8_PIN, "TX8"));
    bi_decl(bi_1pin_with_name(TX9_PIN, "TX9"));
    bi_decl(bi_1pin_with_name(TXA_PIN, "TXA"));
    bi_decl(bi_1pin_with_name(TXB_PIN, "TXB"));
    bi_decl(bi_1pin_with_name(CS0_PIN, "CS0"));
    bi_decl(bi_1pin_with_name(CS1_PIN, "CS1"));
    bi_decl(bi_1pin_with_name(CS2_PIN, "CS2"));
    bi_decl(bi_1pin_with_name(CK0_PIN, "CK0"));
    bi_decl(bi_1pin_with_name(CK1_PIN, "CK1"));
    bi_decl(bi_1pin_with_name(CK2_PIN, "CK2"));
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
