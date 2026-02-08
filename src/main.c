/*
 * Project: DE10-Standard Texas Hold'em Poker Game
 *
 * Poker game logic in this project was inspired by:
 * https://github.com/Dkhan213/Poker-Player-Application
 *
 */
#include "../include/hal.h"
#include "../include/poker.h"
#include <stdio.h>
#include <string.h>

int main(void) {
  if (!hal_init()) {
    fprintf(stderr, "HAL init failed\n");
    return 1;
  }

  PokerGame g;
  poker_init(&g);

  while (1) {
    HalInput in = hal_read_input();

    bool changed = poker_step(&g, in.chip_amount, (int)in.action);

    HalOutput out;
    memset(&out, 0, sizeof(out));

    out.led_mask = in.switch_mask & 0x1F;

    // 7-seg:
    // show chip amount when betting/raising, else bankroll
    if (in.action == ACT_BET_CALL || in.action == ACT_RAISE) {
      out.sevenseg_show_bankroll = false;
      out.sevenseg_value = in.chip_amount;
    } else {
      out.sevenseg_show_bankroll = true;
      out.sevenseg_value = poker_get_bankroll_active(&g);
    }

    poker_render_lcd(&g, out.lcd_text, (int)sizeof(out.lcd_text));

    if (changed) {
      hal_write_output(&out);
    }

    hal_sleep_ms(10);
  }

  hal_shutdown();
  return 0;
}
