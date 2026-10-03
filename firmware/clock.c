#include <stdbool.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"

typedef uint16_t word;

#define DOUT0_PIN 2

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
#define CL_PIN 15

#define PINC 14

const uint pins[] = {
    D0_PIN, D1_PIN, D2_PIN, D3_PIN, D4_PIN, D5_PIN,
    D6_PIN, D7_PIN, D8_PIN, D9_PIN, DA_PIN, DB_PIN,
    CS_PIN, CL_PIN};

bool init()
{
    for (int i = 0; i < PINC; i++)
    {
        gpio_init(pins[i]);
        gpio_set_dir(pins[i], GPIO_OUT);
        gpio_set_drive_strength(pins[i], GPIO_DRIVE_STRENGTH_4MA);
        gpio_put(pins[i], pins[i] == CS_PIN ? 1 : 0);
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
    bi_decl(bi_1pin_with_name(CL_PIN, "CL"));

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
