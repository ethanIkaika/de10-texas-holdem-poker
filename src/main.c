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

    /*
      Board-specific convenience:
      - During normal play, KEY3 sends ACT_FOLD
      - On the result screen, use KEY3 as "play again"
    */
    if (g.state == ST_RESULT && in.action == ACT_FOLD) {
      in.action = ACT_YES;
    }

    bool changed = poker_step(&g, in.chip_amount, (int)in.action);

    HalOutput out;
    memset(&out, 0, sizeof(out));

    /* Mirror switch state directly to LEDs */
    out.led_mask = in.switch_mask & 0x1F;

    /*
      7-seg behavior:
      - if chip switches are active, show selected chip amount
      - otherwise show active player's bankroll
    */
    if (in.chip_amount > 0) {
      out.sevenseg_show_bankroll = false;
      out.sevenseg_value = in.chip_amount;
    } else {
      out.sevenseg_show_bankroll = true;
      out.sevenseg_value = poker_get_bankroll_active(&g);
    }

    poker_render_lcd(&g, out.lcd_text, (int)sizeof(out.lcd_text));

    /* Always update outputs so LEDs respond immediately to switch changes */
    hal_write_output(&out);

    (void)changed; /* keep for now in case you want it later */

    hal_sleep_ms(10);
  }

  hal_shutdown();
  return 0;
}