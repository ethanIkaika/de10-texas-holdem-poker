#include "../include/hal.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static int last_chip = 0;

bool hal_init(void) { return true; }
void hal_shutdown(void) {}

static Action parse_action(char c) {
  switch (c) {
    case 'b': return ACT_BET_CALL;
    case 'r': return ACT_RAISE;
    case 'c': return ACT_CHECK;
    case 'f': return ACT_FOLD;
    case 'p': return ACT_PASS_TURN;
    case 'y': return ACT_YES;
    case 'n': return ACT_NO;
    default:  return ACT_NONE;
  }
}

HalInput hal_read_input(void) {
  HalInput in = {0};

  printf("\nCommand [b=bet/call r=raise c=check f=fold p=pass y=yes n=no] (ex: b 100): ");

  char line[128];
  if (!fgets(line, sizeof(line), stdin)) {
    in.action = ACT_NONE;
    in.chip_amount = 0;
    return in;
  }

  char cmd = 0;
  int amt = 0;
  int n = sscanf(line, " %c %d", &cmd, &amt);

  in.action = parse_action(cmd);

  if (n >= 2) last_chip = amt;
  in.chip_amount = last_chip;

  in.switch_mask = 0;
  return in;
}

void hal_write_output(const HalOutput *out) {
  printf("\n================ LCD ================\n%s\n", out->lcd_text);
  printf("============= OUTPUTS ==============\n");
  printf("LED Mask (SW0-4): 0x%02X\n", (unsigned)(out->led_mask & 0x1F));
  printf("7SEG Mode: %s | Value: %d\n",
         out->sevenseg_show_bankroll ? "BANKROLL" : "BET",
         out->sevenseg_value);
  printf("====================================\n");
}

void hal_sleep_ms(int ms) {
  struct timespec ts;
  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (ms % 1000) * 1000000L;
  nanosleep(&ts, NULL);
}
