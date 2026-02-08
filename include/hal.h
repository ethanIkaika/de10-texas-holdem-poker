#ifndef HAL_H
#define HAL_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
  ACT_NONE = 0,

  // gameplay
  ACT_BET_CALL,
  ACT_RAISE,
  ACT_CHECK,
  ACT_FOLD,
  ACT_PASS_TURN,

  // console-only for “Play again?”
  ACT_YES,
  ACT_NO
} Action;

typedef struct {
  int chip_amount;         // switch-sum total (console: last amount typed)
  uint32_t switch_mask;    // optional
  Action action;           // debounced action press
} HalInput;

typedef struct {
  bool sevenseg_show_bankroll;
  int  sevenseg_value;

  // LCD text (console prints this; DE10 will send to LCD)
  char lcd_text[512];

  // LEDs mirror chip switches (bits 0..4 used)
  uint32_t led_mask;
} HalOutput;

bool hal_init(void);
void hal_shutdown(void);

HalInput hal_read_input(void);
void hal_write_output(const HalOutput *out);

void hal_sleep_ms(int ms);

#endif
