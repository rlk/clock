#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "pico/time.h"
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

#define TX0_PIN 2   // transmit data 0
#define TX1_PIN 3   // transmit data 1
#define TX2_PIN 4   // transmit data 2
#define TX3_PIN 5   // transmit data 3
#define TX4_PIN 6   // transmit data 4
#define TX5_PIN 7   // transmit data 5
#define TX6_PIN 8   // transmit data 6
#define TX7_PIN 9   // transmit data 7
#define TX8_PIN 10  // transmit data 8
#define TX9_PIN 11  // transmit data 9
#define TXA_PIN 12  // transmit data 10
#define TXB_PIN 13  // transmit data 11
#define CS0_PIN 14  // chip select 0
#define CS1_PIN 15  // chip select 1
#define CS2_PIN 16  // chip select 2
#define CK0_PIN 17  // clock 0
#define CK1_PIN 18  // clock 1
#define CK2_PIN 19  // clock 2
#define SELA_PIN 20 // select rotary encoder A
#define SELB_PIN 21 // select rotary encoder B
#define SWCH_PIN 22 // run / set switch
#define ADJA_PIN 26 // adjust rotary encoder A
#define ADJB_PIN 27 // adjust rotary encoder B

#define TICK_DELAY 100000   // tick delay in microseconds
#define DEBOUNCE_DELAY 5000 // debounce delay in microseconds
#define PIO_CLOCK 2         // PIO clock clock rate in MHz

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
static bool toggle = false;

bool tick(repeating_timer_t *timer)
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            const int x = (((r + c + counter) % 32) + 32) % 32;

            buffer[r][c].dot = 0;
            buffer[r][c].digit = x > 25 ? 0x20 : 0x41 + x;
            buffer[r][c].intensity = 3;
        }
    }
    counter = toggle ? counter - 1 : counter + 1;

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

#define GPIO_IRQ_EDGE (GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL)

int64_t swch_irq_enable_callback(alarm_id_t id, void *data)
{
    gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, true);
    return 0;
}

int64_t sela_irq_enable_callback(alarm_id_t id, void *data)
{
    gpio_set_irq_enabled(SELA_PIN, GPIO_IRQ_EDGE, true);
    return 0;
}

int64_t selb_irq_enable_callback(alarm_id_t id, void *data)
{
    gpio_set_irq_enabled(SELB_PIN, GPIO_IRQ_EDGE, true);
    return 0;
}

int64_t adja_irq_enable_callback(alarm_id_t id, void *data)
{
    gpio_set_irq_enabled(ADJA_PIN, GPIO_IRQ_EDGE, true);
    return 0;
}

int64_t adjb_irq_enable_callback(alarm_id_t id, void *data)
{
    gpio_set_irq_enabled(ADJB_PIN, GPIO_IRQ_EDGE, true);
    return 0;
}

void gpio_irq(uint gpio, uint32_t events)
{
    switch (gpio)
    {
    case SWCH_PIN:
        bool state = gpio_get(SWCH_PIN);

        if (toggle != state)
        {
            toggle = state;
            gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, false);
            add_alarm_in_us(DEBOUNCE_DELAY, swch_irq_enable_callback, NULL, true);
        }
        break;
    }
}

//------------------------------------------------------------------------------

bool init()
{
    memset(&tick_timer, 0, sizeof(repeating_timer_t));

    sm = pio_claim_unused_sm(pio0, true);

    uint offset = pio_add_program(pio0, &parallel_program);
    float clkdiv = (float)clock_get_hz(clk_sys) / 1000000.0f / PIO_CLOCK;

    parallel_program_init(pio0, sm, offset, clkdiv, TX0_PIN, CS0_PIN, CK0_PIN);

    irq_set_enabled(IO_IRQ_BANK0, true);

    gpio_init(SWCH_PIN);
    gpio_pull_up(SWCH_PIN);

    gpio_set_irq_callback(gpio_irq);
    gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, true);

    toggle = gpio_get(SWCH_PIN);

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
    bi_decl(bi_1pin_with_name(SELA_PIN, "SELA"));
    bi_decl(bi_1pin_with_name(SELB_PIN, "SELB"));
    bi_decl(bi_1pin_with_name(SWCH_PIN, "SET"));
    bi_decl(bi_1pin_with_name(ADJA_PIN, "ADJA"));
    bi_decl(bi_1pin_with_name(ADJB_PIN, "ADJB"));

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
