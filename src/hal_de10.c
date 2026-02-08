#include "../include/hal.h"

bool hal_init(void) { return true; }
void hal_shutdown(void) {}

HalInput hal_read_input(void) {
  HalInput in = {0};
  // TODO: read KEY/SW, debounce, compute chip sum, etc.
  return in;
}

void hal_write_output(const HalOutput *out) {
  (void)out;
  // TODO: write LEDs, LCD, 7-seg via FPGA/HPS mapping
}

void hal_sleep_ms(int ms) { (void)ms; }
