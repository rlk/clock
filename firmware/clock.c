#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "parallel.pio.h"
#include "pico/binary_info.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "set.h"
#include "work.h"

#define DEVICES 12  // number of display devices
#define DIGITS 8    // number of digits per device
#define BITS 16     // number of bits per command
#define MAXC 16     // maximum number of commands

#define TX0_PIN 2    // transmit data 0
#define TX1_PIN 3    // transmit data 1
#define TX2_PIN 4    // transmit data 2
#define TX3_PIN 5    // transmit data 3
#define TX4_PIN 6    // transmit data 4
#define TX5_PIN 7    // transmit data 5
#define TX6_PIN 8    // transmit data 6
#define TX7_PIN 9    // transmit data 7
#define TX8_PIN 10   // transmit data 8
#define TX9_PIN 11   // transmit data 9
#define TXA_PIN 12   // transmit data 10
#define TXB_PIN 13   // transmit data 11
#define CS0_PIN 14   // chip select 0
#define CS1_PIN 15   // chip select 1
#define CS2_PIN 16   // chip select 2
#define CK0_PIN 17   // clock 0
#define CK1_PIN 18   // clock 1
#define CK2_PIN 19   // clock 2
#define ADJA_PIN 20  // adjust rotary encoder
#define ADJB_PIN 21  // adjust rotary encoder
#define SWCH_PIN 22  // run / set switch
#define SELA_PIN 26  // select rotary encoder
#define SELB_PIN 27  // select rotary encoder

#define MAIN_TICK_DELAY 10000     // Main thread tick delay in µs
#define RTRY_DEBOUNCE_DELAY 250   // Rotary encoder debounce delay in µs
#define SWCH_DEBOUNCE_DELAY 5000  // Switch debounce delay in µs
#define PIO_CLOCK 2               // PIO clock clock rate in MHz

//------------------------------------------------------------------------------

struct map {
  unsigned int pin : 6;
  unsigned int row : 2;
  unsigned int col : 5;
};

static const struct map bufmap[] = {
    {TX0_PIN, 0, 0}, {TX1_PIN, 0, 8}, {TX2_PIN, 0, 16}, {TX3_PIN, 0, 24},
    {TX4_PIN, 1, 0}, {TX5_PIN, 1, 8}, {TX6_PIN, 1, 16}, {TX7_PIN, 1, 24},
    {TX8_PIN, 2, 0}, {TX9_PIN, 2, 8}, {TXA_PIN, 2, 16}, {TXB_PIN, 2, 24},
};

static unit     buffer[ROWS][COLS];
static uint16_t command[DEVICES][MAXC];
static int      commands;

static uint sm;

static repeating_timer_t  main_tick_timer;
static repeating_timer_t  work_tick_timer;
static critical_section_t critical_section;

static bool swch;
static bool sela;
static bool selb;
static bool adja;
static bool adjb;

static int intensity = 3;

static void update();

//------------------------------------------------------------------------------

void pio_put() {
  uint32_t data[MAXC][BITS];

  memset(data, 0, sizeof(data));

  for (int i = 0; i < commands; i++) {
    for (int b = 0; b < BITS; b++) {
      for (int d = 0; d < DEVICES; d++) {
        data[i][BITS - b - 1] |= ((command[d][i] >> b) & 1) << d;
      }
    }
  }
  for (int i = 0; i < commands; i++) {
    for (int b = 0; b < BITS; b++) {
      pio_sm_put_blocking(pio0, sm, data[i][b]);
    }
  }
}

//------------------------------------------------------------------------------

#define CHARMAX 32

static int  charc = 0;
static char charv[CHARMAX];

static void charin() {
  int c;

  while ((c = stdio_getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
    switch (c) {
      case 5:
        printf("https://github.com/rlk/clock\n");
        break;
      case 10:
      case 13:
        charv[charc] = 0;
        charc        = 0;
        set_time((time_t) atoi(charv));
        stdio_putchar('\n');
        break;
      default:
        if (c && charc < CHARMAX) {
          charv[charc++] = (char) c;
          charv[charc]   = 0;
          stdio_putchar(c);
        }
    }
  }
}

//------------------------------------------------------------------------------

static const int encoder[4][4] = {
    {+0, +1, -1, +0},
    {-1, +0, +0, +1},
    {+1, +0, +0, -1},
    {+0, -1, +1, +0},
};

static int select_state;
static int select_count;
static int select_prev;

static int adjust_state;
static int adjust_count;
static int adjust_prev;

static void select_event(int state) {
  select_count += encoder[select_state][state];
  select_state = state;

  if (select_state == 3) {
    if (select_count > select_prev) {
      clk_select(+1);
      update();
      select_prev = select_count;
    }
    if (select_count < select_prev) {
      clk_select(-1);
      update();
      select_prev = select_count;
    }
  }
}

static void adjust_event(int state) {
  adjust_count += encoder[adjust_state][state];
  adjust_state = state;

  if (adjust_state == 3) {
    if (adjust_count > adjust_prev) {
      clk_adjust(+1);
      update();
      adjust_prev = adjust_count;
    }
    if (adjust_count < adjust_prev) {
      clk_adjust(-1);
      update();
      adjust_prev = adjust_count;
    }
  }
}

static void switch_event(int state) {
  clk_switch(state);
}

//------------------------------------------------------------------------------

#define GPIO_IRQ_EDGE (GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL)

static int64_t swch_irq_enable(alarm_id_t id, void* data) {
  gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, true);
  return 0;
}

static int64_t sela_irq_enable(alarm_id_t id, void* data) {
  gpio_set_irq_enabled(SELA_PIN, GPIO_IRQ_EDGE, true);
  return 0;
}

static int64_t selb_irq_enable(alarm_id_t id, void* data) {
  gpio_set_irq_enabled(SELB_PIN, GPIO_IRQ_EDGE, true);
  return 0;
}

static int64_t adja_irq_enable(alarm_id_t id, void* data) {
  gpio_set_irq_enabled(ADJA_PIN, GPIO_IRQ_EDGE, true);
  return 0;
}

static int64_t adjb_irq_enable(alarm_id_t id, void* data) {
  gpio_set_irq_enabled(ADJB_PIN, GPIO_IRQ_EDGE, true);
  return 0;
}

static void gpio_irq(uint gpio, uint32_t events) {
  bool state;

  switch (gpio) {
    case SWCH_PIN:
      if (swch != (state = gpio_get(SWCH_PIN))) {
        swch = state;
        switch_event(swch);
        gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, false);
        add_alarm_in_us(SWCH_DEBOUNCE_DELAY, swch_irq_enable, NULL, true);
      }
      break;
    case SELA_PIN:
      if (sela != (state = gpio_get(SELA_PIN))) {
        sela = state;
        select_event((sela << 1) | selb);
        gpio_set_irq_enabled(SELA_PIN, GPIO_IRQ_EDGE, false);
        add_alarm_in_us(RTRY_DEBOUNCE_DELAY, sela_irq_enable, NULL, true);
      }
      break;
    case SELB_PIN:
      if (selb != (state = gpio_get(SELB_PIN))) {
        selb = state;
        select_event((sela << 1) | selb);
        gpio_set_irq_enabled(SELB_PIN, GPIO_IRQ_EDGE, false);
        add_alarm_in_us(RTRY_DEBOUNCE_DELAY, selb_irq_enable, NULL, true);
      }
      break;
    case ADJA_PIN:
      if (adja != (state = gpio_get(ADJA_PIN))) {
        adja = state;
        adjust_event((adja << 1) | adjb);
        gpio_set_irq_enabled(ADJA_PIN, GPIO_IRQ_EDGE, false);
        add_alarm_in_us(RTRY_DEBOUNCE_DELAY, adja_irq_enable, NULL, true);
      }
      break;
    case ADJB_PIN:
      if (adjb != (state = gpio_get(ADJB_PIN))) {
        adjb = state;
        adjust_event((adja << 1) | adjb);
        gpio_set_irq_enabled(ADJB_PIN, GPIO_IRQ_EDGE, false);
        add_alarm_in_us(RTRY_DEBOUNCE_DELAY, adjb_irq_enable, NULL, true);
      }
      break;
  }
}

//------------------------------------------------------------------------------

static time_t previous = 0;

static bool main_tick(repeating_timer_t* timer) {
  const time_t current = time(NULL);

  // Set the current time but do not interrupt a running calculation.
  if (previous != current) {
    if (clk_working()) {
      clk_time(current);
    } else {
      update();
    }
    previous = current;
  }

  clk_main(buffer);

  for (int d = 0; d < DEVICES; d++) {
    int n = 0;

    command[d][n++] = 0x0441;
    command[d][n++] = 0x0CFF;

    for (int i = 0; i < DIGITS; i++) {
      const int r = bufmap[d].row;
      const int c = bufmap[d].col + i;

      command[d][n++] =
          0x2000 | (i << 8) | (buffer[r][c].dot << 7) | buffer[r][c].digit;
    }

    for (int i = 0; i < DIGITS / 2; i++) {
      const int r = bufmap[d].row;
      const int c = bufmap[d].col;

      command[d][n++] = 0x1000 | (i << 8) |
                        (buffer[r][c + 2 * i + 0].intensity << 0) |
                        (buffer[r][c + 2 * i + 1].intensity << 4);
    }
    commands = n;
  }

  pio_put();

  return true;
}

static bool main_init() {
  sm = pio_claim_unused_sm(pio0, true);

  uint  offset = pio_add_program(pio0, &parallel_program);
  float clkdiv = (float) clock_get_hz(clk_sys) / 1000000.0f / PIO_CLOCK;

  parallel_program_init(pio0, sm, offset, clkdiv, TX0_PIN, CS0_PIN, CK0_PIN);

  irq_set_enabled(IO_IRQ_BANK0, true);

  gpio_init(SWCH_PIN);
  gpio_init(SELA_PIN);
  gpio_init(SELB_PIN);
  gpio_init(ADJA_PIN);
  gpio_init(ADJB_PIN);

  gpio_pull_up(SWCH_PIN);
  gpio_pull_up(SELA_PIN);
  gpio_pull_up(SELB_PIN);
  gpio_pull_up(ADJA_PIN);
  gpio_pull_up(ADJB_PIN);

  swch = gpio_get(SWCH_PIN);
  sela = gpio_get(SELA_PIN);
  selb = gpio_get(SELB_PIN);
  adja = gpio_get(ADJA_PIN);
  adjb = gpio_get(ADJB_PIN);

  select_state = (sela << 1) | selb;
  select_count = 0;
  select_prev  = 0;

  adjust_state = (adja << 1) | adjb;
  adjust_count = 0;
  adjust_prev  = 0;

  gpio_set_irq_callback(gpio_irq);

  gpio_set_irq_enabled(SWCH_PIN, GPIO_IRQ_EDGE, true);
  gpio_set_irq_enabled(SELB_PIN, GPIO_IRQ_EDGE, true);
  gpio_set_irq_enabled(SELA_PIN, GPIO_IRQ_EDGE, true);
  gpio_set_irq_enabled(ADJB_PIN, GPIO_IRQ_EDGE, true);
  gpio_set_irq_enabled(ADJA_PIN, GPIO_IRQ_EDGE, true);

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
  bi_decl(bi_1pin_with_name(SWCH_PIN, "SET"));
  bi_decl(bi_1pin_with_name(SELA_PIN, "SELA"));
  bi_decl(bi_1pin_with_name(SELB_PIN, "SELB"));
  bi_decl(bi_1pin_with_name(ADJA_PIN, "ADJA"));
  bi_decl(bi_1pin_with_name(ADJB_PIN, "ADJB"));

  add_repeating_timer_us(-MAIN_TICK_DELAY, main_tick, NULL, &main_tick_timer);

  return true;
}

static void main_entry() {
  if (main_init()) {
    while (true) {
      __wfi();
    }
  }
}

//------------------------------------------------------------------------------

static void enter() {
  critical_section_enter_blocking(&critical_section);
}

static void leave() {
  critical_section_exit(&critical_section);
}

static bool yield() {
  return multicore_fifo_rvalid();
}

static void update() {
  clk_time(time(NULL));

  if (multicore_fifo_wready()) {
    multicore_fifo_push_blocking(WORK_GO);
  }
}

static void work_entry() {
  clk_init(enter, leave, yield);
  multicore_fifo_drain();
  while (true) {
    if (multicore_fifo_pop_blocking()) {
      if (clk_work() == false) {
        multicore_fifo_drain();
      }
    }
  }
}

//------------------------------------------------------------------------------

int main() {
  stdio_init_all();
  stdio_set_chars_available_callback(charin, NULL);

  set_init();
  critical_section_init(&critical_section);

  multicore_reset_core1();
  multicore_launch_core1(work_entry);

  main_entry();
}
