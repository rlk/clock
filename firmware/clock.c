#include <stdio.h>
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

#define DALL_MASK ( \
    (1u << D0_PIN) | (1u << D1_PIN) | (1u << D2_PIN) | \
    (1u << D3_PIN) | (1u << D4_PIN) | (1u << D5_PIN) | \
    (1u << D6_PIN) | (1u << D7_PIN) | (1u << D8_PIN) | \
    (1u << D9_PIN) | (1u << DA_PIN) | (1u << DB_PIN))

#define TICK_DELAY 100000 // tick delay in microseconds
#define OUT_DELAY 10      // data delay in microseconds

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

    static word argument[ARGS][MAXD];
    static int arguments;

    static repeating_timer_t tick_timer;
    static repeating_timer_t out_timer;

    //------------------------------------------------------------------------------

#define ST_CSLO 1
#define ST_CLKLO 2
#define ST_CLKHI 3
#define ST_CSHI 4
#define ST_END 5

    static int out_state;
    static int out_arg;
    static int out_bit;

    static bool out_value(int a, int d, int b)
    {
        return (argument[a][d] >> (BITS - b - 1)) & 1;
    }

    bool out_step(repeating_timer_t *timer)
    {
        switch (out_state)
        {
        case ST_CSLO:
            gpio_put(CS_PIN, 0);
            out_state = ST_CLKLO;
            out_bit = 0;
            break;

        case ST_CLKLO:
            gpio_put(CLK_PIN, 0);

            for (int d = 0; d < MAXD; d++)
                gpio_put(bufmap[d].pin, out_value(out_arg, d, out_bit));
            out_state = ST_CLKHI;
            break;

        case ST_CLKHI:
            gpio_put(CLK_PIN, 1);

            if (++out_bit < BITS)
                out_state = ST_CLKLO;
            else
                out_state = ST_CSHI;
            break;

        case ST_CSHI:
            gpio_put(CS_PIN, 1);
            gpio_put(CLK_PIN, 0);
            gpio_clr_mask(DALL_MASK);

            if (++out_arg < arguments)
                out_state = ST_CSLO;
            else
                out_state = ST_END;
            break;

        default:
            gpio_put(LED_PIN, 0);
            return false;
        }
        return true;
    }

    void out_start()
    {
        gpio_put(LED_PIN, 1);
        out_state = ST_CSLO;
        out_arg = 0;
        add_repeating_timer_us(-OUT_DELAY, out_step, NULL, &out_timer);
    }

    //------------------------------------------------------------------------------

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

        for (int d = 0; d < MAXD; d++)
        {
            int n = 0;

            argument[n++][d] = 0x0401;
            argument[n++][d] = 0x0CFF;
            argument[n++][d] = 0x0203;

            for (int i = 0; i < DIGITS; i++)
            {
                const int r = bufmap[d].row;
                const int c = bufmap[d].col + i;

                argument[n++][d] = 0x2000 | (i << 8) | buffer[r][c].digit;
            }
            arguments = n;
        }

        counter += 1;
        out_start();
        return true;
    }

    //------------------------------------------------------------------------------

    static const uint pin[] = {
        D0_PIN, D1_PIN, D2_PIN, D3_PIN, D4_PIN, D5_PIN,
        D6_PIN, D7_PIN, D8_PIN, D9_PIN, DA_PIN, DB_PIN,
        CS_PIN, CLK_PIN, LED_PIN};

    static const size_t pincount = sizeof(pin) / sizeof(uint);

    bool init()
    {
        memset(&tick_timer, 0, sizeof(repeating_timer_t));
        memset(&out_timer, 0, sizeof(repeating_timer_t));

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
