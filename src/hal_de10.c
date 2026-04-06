#include "../include/hal.h"
#include "../include/lcd12864.h"
#include "../include/poker.h"

#include "../include/address_map_arm.h"

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include <string.h>

/*
  DE10 HAL backend (ready for next session)
  ----------------------------------------
  - FPGA peripherals (SW/KEY/LEDR/HEX) use LW bridge memory-mapped I/O
  - 128x64 dot LCD uses HPS SPI + GPIO (lcd12864.[ch])

  Next time:
  - confirm /dev/spidevX.Y exists on your image
  - set LCD_GPIO_DC / LCD_GPIO_RST values in lcd12864.h
*/

static int g_mem_fd = -1;
static void *g_lw_virtual = NULL;

static volatile uint32_t *LEDR_ptr = NULL;
static volatile uint32_t *SW_ptr   = NULL;
static volatile uint32_t *KEY_ptr  = NULL;
static volatile uint32_t *HEX30_ptr = NULL;
static volatile uint32_t *HEX54_ptr = NULL;

static uint32_t read_pio(volatile uint32_t *base) {
  return *(base + PIO_DATA);
}

static void write_pio(volatile uint32_t *base, uint32_t v) {
  *(base + PIO_DATA) = v;
}

/* Chip mapping: SW0=$5, SW1=$10, SW2=$25, SW3=$50, SW4=$100 */
static int chip_value_from_switches(uint32_t sw_mask) {
  int total = 0;
  if (sw_mask & (1u<<0)) total += 5;
  if (sw_mask & (1u<<1)) total += 10;
  if (sw_mask & (1u<<2)) total += 25;
  if (sw_mask & (1u<<3)) total += 50;
  if (sw_mask & (1u<<4)) total += 100;
  return total;
}

bool hal_init(void) {
  g_mem_fd = open("/dev/mem", (O_RDWR | O_SYNC));
  if (g_mem_fd < 0) {
    perror("hal_de10: open /dev/mem failed");
    return false;
  }

  g_lw_virtual = mmap(NULL, LW_BRIDGE_SPAN, (PROT_READ | PROT_WRITE), MAP_SHARED, g_mem_fd, LW_BRIDGE_BASE);
  if (g_lw_virtual == MAP_FAILED) {
    perror("hal_de10: mmap LW bridge failed");
    close(g_mem_fd);
    g_mem_fd = -1;
    return false;
  }

  /* Map PIO pointers */
  LEDR_ptr  = (volatile uint32_t *)((uint8_t *)g_lw_virtual + LEDR_BASE);
  SW_ptr    = (volatile uint32_t *)((uint8_t *)g_lw_virtual + SW_BASE);
  KEY_ptr   = (volatile uint32_t *)((uint8_t *)g_lw_virtual + KEY_BASE);
  HEX30_ptr = (volatile uint32_t *)((uint8_t *)g_lw_virtual + HEX3_HEX0_BASE);
  HEX54_ptr = (volatile uint32_t *)((uint8_t *)g_lw_virtual + HEX5_HEX4_BASE);

  /* Init LCD layer (SPI/GPIO) */
  if (!lcd12864_init()) {
    fprintf(stderr, "hal_de10: lcd12864_init failed (check /dev/spidev* and GPIO settings)\n");
    /* Not fatal: you can still test LEDs/switches/HEX */
  }

  return true;
}

void hal_shutdown(void) {
  lcd12864_shutdown();

  if (g_lw_virtual && g_lw_virtual != MAP_FAILED) {
    munmap(g_lw_virtual, LW_BRIDGE_SPAN);
    g_lw_virtual = NULL;
  }
  if (g_mem_fd >= 0) {
    close(g_mem_fd);
    g_mem_fd = -1;
  }
}

HalInput hal_read_input(void) {
  HalInput in;
  memset(&in, 0, sizeof(in));

  /* Read switches (chip selection) */
  uint32_t sw = read_pio(SW_ptr) & CHIP_SW_MASK;
  in.switch_mask = sw;
  in.chip_amount = chip_value_from_switches(sw);

  /* Read keys (active-low on DE boards typically) */
  uint32_t keys = read_pio(KEY_ptr) & 0xF;

  /* TODO: Debounce keys properly next session.
     For now, map one key press to an action.
     You can change these mappings to match your Milestone plan:

     Example mapping (customize):
       KEY0 -> PASS
       KEY1 -> BET/CALL
       KEY2 -> CHECK
       KEY3 -> FOLD
     Raise can be a second mode or a long-press later, or use JP1/JP2.
  */
  if (!(keys & (1u<<0))) in.action = ACT_PASS_TURN;
  else if (!(keys & (1u<<1))) in.action = ACT_BET_CALL;
  else if (!(keys & (1u<<2))) in.action = ACT_CHECK;
  else if (!(keys & (1u<<3))) in.action = ACT_FOLD;
  else in.action = ACT_NONE;

  return in;
}

void hal_write_output(const HalOutput *out) {
  /* LEDs mirror chip switches (SW0..SW4) */
  write_pio(LEDR_ptr, out->led_mask & CHIP_SW_MASK);

  /* TODO: 7-seg encoding depends on your HEX decoder mapping.
     If you already have display.c from Plinko, call that logic here instead.
     For now we just write raw values (won’t display correctly until encoded).
  */
  (void)HEX30_ptr;
  (void)HEX54_ptr;

  /* LCD: write 4 lines (placeholder) */
  /* Split out->lcd_text into up to 4 lines */
  const char *l1 = out->lcd_text;
  const char *l2 = "";
  const char *l3 = "";
  const char *l4 = "";

  /* Simple newline split */
  static char buf[512];
  strncpy(buf, out->lcd_text, sizeof(buf)-1);
  buf[sizeof(buf)-1] = '\0';

  char *lines[4] = { buf, NULL, NULL, NULL };
  int count = 1;

  for (char *p = buf; *p && count < 4; p++) {
    if (*p == '\n') {
      *p = '\0';
      lines[count++] = p + 1;
    }
  }

  l1 = lines[0] ? lines[0] : "";
  l2 = lines[1] ? lines[1] : "";
  l3 = lines[2] ? lines[2] : "";
  l4 = lines[3] ? lines[3] : "";

  lcd12864_write_lines(l1, l2, l3, l4);
}

void hal_sleep_ms(int ms) {
  usleep(ms * 1000);
}