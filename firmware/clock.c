#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"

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

#define TICK_DELAY 10000 // tick delay in microseconds
#define DATA_DELAY 1     // data delay in microseconds

//------------------------------------------------------------------------------

typedef uint16_t word;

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
    unsigned int intensty : 4;
};

#define ROWS 3
#define COLS 32
#define MAXD 12

const struct map bufmap[] = {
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

struct state buffer[ROWS][COLS];

repeating_timer_t tick_timer;
repeating_timer_t data_timer;

//------------------------------------------------------------------------------

int row;
int col;

bool tick_step(repeating_timer_t *timer)
{
    return true;
}

bool tick_begin(repeating_timer_t *timer)
{
    gpio_put(LED_PIN, 1);
    row = 0;
    col = 0;
    add_repeating_timer_us(-DATA_DELAY, tick_step, NULL, &data_timer);
    return true;
}

void tick_end()
{
    cancel_repeating_timer(&data_timer);
    gpio_put(LED_PIN, 0);
}

//------------------------------------------------------------------------------

const uint pin[] = {
    D0_PIN, D1_PIN, D2_PIN, D3_PIN, D4_PIN, D5_PIN,
    D6_PIN, D7_PIN, D8_PIN, D9_PIN, DA_PIN, DB_PIN,
    CS_PIN, CLK_PIN, LED_PIN};

const size_t pincount = sizeof(pin) / sizeof(uint);

bool init()
{
    memset(&tick_timer, 0, sizeof(repeating_timer_t));
    memset(&data_timer, 0, sizeof(repeating_timer_t));

    for (int i = 0; i < pincount; i++)
    {
        gpio_init(pin[i]);
        gpio_set_dir(pin[i], GPIO_OUT);
        gpio_set_drive_strength(pin[i], GPIO_DRIVE_STRENGTH_2MA);
        gpio_put(pin[i], pin[i] == CS_PIN ? 1 : 0);
    }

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

    add_repeating_timer_us(-TICK_DELAY, tick_begin, NULL, &tick_timer);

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
