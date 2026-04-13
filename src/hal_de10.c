#include "../include/hal.h"
#include "../include/lcd.h"
#include "../include/poker.h"
#include "../address_map_arm.h"

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include <string.h>

static int g_mem_fd = -1;
static void *g_lw_virtual = NULL;

static volatile uint32_t *LEDR_ptr  = NULL;
static volatile uint32_t *SW_ptr    = NULL;
static volatile uint32_t *KEY_ptr   = NULL;
static volatile uint32_t *HEX30_ptr = NULL;
static volatile uint32_t *HEX54_ptr = NULL;

/* Track previous key state so one press = one action */
static uint32_t prev_keys = 0;
/* Track last displayed text so PuTTY only updates when screen changes */
static char last_lcd_text[512] = {0};

static uint32_t read_pio(volatile uint32_t *base)
{
    return *(base + PIO_DATA);
}

static void write_pio(volatile uint32_t *base, uint32_t value)
{
    *(base + PIO_DATA) = value;
}

/* SW0=$5, SW1=$10, SW2=$25, SW3=$50, SW4=$100 */
static int chip_value_from_switches(uint32_t sw_mask)
{
    int total = 0;

    if (sw_mask & (1u << 0)) total += 5;
    if (sw_mask & (1u << 1)) total += 10;
    if (sw_mask & (1u << 2)) total += 25;
    if (sw_mask & (1u << 3)) total += 50;
    if (sw_mask & (1u << 4)) total += 100;

    return total;
}

/* 7-segment encoding for DE10_Standard_Computer */
static uint8_t sevenseg_encode_digit(int digit)
{
    switch (digit)
    {
        case 0: return 0x3F;
        case 1: return 0x06;
        case 2: return 0x5B;
        case 3: return 0x4F;
        case 4: return 0x66;
        case 5: return 0x6D;
        case 6: return 0x7D;
        case 7: return 0x07;
        case 8: return 0x7F;
        case 9: return 0x67;
        default: return 0x00;
    }
}

static void write_sevenseg_decimal(int value)
{
    if (value < 0) value = 0;
    if (value > 999999) value = 999999;

    int d0 = value % 10; value /= 10;
    int d1 = value % 10; value /= 10;
    int d2 = value % 10; value /= 10;
    int d3 = value % 10; value /= 10;
    int d4 = value % 10; value /= 10;
    int d5 = value % 10;

    uint32_t hex30 =
        ((uint32_t)sevenseg_encode_digit(d3) << 24) |
        ((uint32_t)sevenseg_encode_digit(d2) << 16) |
        ((uint32_t)sevenseg_encode_digit(d1) << 8)  |
        ((uint32_t)sevenseg_encode_digit(d0) << 0);

    uint32_t hex54 =
        ((uint32_t)sevenseg_encode_digit(d5) << 8) |
        ((uint32_t)sevenseg_encode_digit(d4) << 0);

    write_pio(HEX30_ptr, hex30);
    write_pio(HEX54_ptr, hex54);
}

bool hal_init(void)
{
    g_mem_fd = open("/dev/mem", (O_RDWR | O_SYNC));
    if (g_mem_fd < 0)
    {
        perror("hal_de10: open /dev/mem failed");
        return false;
    }

    g_lw_virtual = mmap(NULL,
                        LW_BRIDGE_SPAN,
                        (PROT_READ | PROT_WRITE),
                        MAP_SHARED,
                        g_mem_fd,
                        LW_BRIDGE_BASE);

    if (g_lw_virtual == MAP_FAILED)
    {
        perror("hal_de10: mmap LW bridge failed");
        close(g_mem_fd);
        g_mem_fd = -1;
        return false;
    }

    LEDR_ptr  = (volatile uint32_t *)((uint8_t *)g_lw_virtual + LEDR_BASE);
    SW_ptr    = (volatile uint32_t *)((uint8_t *)g_lw_virtual + SW_BASE);
    KEY_ptr   = (volatile uint32_t *)((uint8_t *)g_lw_virtual + KEY_BASE);
    HEX30_ptr = (volatile uint32_t *)((uint8_t *)g_lw_virtual + HEX3_HEX0_BASE);
    HEX54_ptr = (volatile uint32_t *)((uint8_t *)g_lw_virtual + HEX5_HEX4_BASE);

    write_pio(LEDR_ptr, 0);
    write_pio(HEX30_ptr, 0x00000000);
    write_pio(HEX54_ptr, 0x00000000);

    printf("\n========================================\n");
    printf(" DE10 Poker Controls\n");
    printf("========================================\n");
    printf(" KEY0 = PASS / Continue\n");
    printf(" KEY1 = BET / CALL\n");
    printf(" KEY2 = CHECK\n");
    printf(" KEY3 = FOLD / PLAY AGAIN\n");
    printf("\n Switch Chip Values:\n");
    printf(" SW0 = $5\n");
    printf(" SW1 = $10\n");
    printf(" SW2 = $25\n");
    printf(" SW3 = $50\n");
    printf(" SW4 = $100\n");
    printf("========================================\n\n");
    fflush(stdout);

    return true;
}

void hal_shutdown(void)
{
    if (LEDR_ptr)  write_pio(LEDR_ptr, 0);
    if (HEX30_ptr) write_pio(HEX30_ptr, 0x00000000);
    if (HEX54_ptr) write_pio(HEX54_ptr, 0x00000000);

    if (g_lw_virtual && g_lw_virtual != MAP_FAILED)
    {
        munmap(g_lw_virtual, LW_BRIDGE_SPAN);
        g_lw_virtual = NULL;
    }

    if (g_mem_fd >= 0)
    {
        close(g_mem_fd);
        g_mem_fd = -1;
    }
}

HalInput hal_read_input(void)
{
    HalInput in;
    memset(&in, 0, sizeof(in));

    uint32_t sw = read_pio(SW_ptr) & CHIP_SW_MASK;
    in.switch_mask = sw;
    in.chip_amount = chip_value_from_switches(sw);

    /*
      Based on your board behavior:
      - KEY0, KEY1, KEY2 appear as active-high bits 0x1, 0x2, 0x4
      - KEY3 appears inverted / unreliable, so detect it as a FALLING edge
        on bit 0x8 (idle high -> pressed low)
    */
    uint32_t raw_keys = read_pio(KEY_ptr) & 0xF;
    uint32_t new_high = raw_keys & ~prev_keys;
    int key3_pressed = ((prev_keys & 0x8) != 0) && ((raw_keys & 0x8) == 0);

    if (new_high & 0x1)
        in.action = ACT_PASS_TURN;
    else if (new_high & 0x2)
        in.action = ACT_BET_CALL;
    else if (new_high & 0x4)
        in.action = ACT_CHECK;
    else if (key3_pressed)
        in.action = ACT_FOLD;
    else
        in.action = ACT_NONE;

    prev_keys = raw_keys;
    return in;
}

void hal_write_output(const HalOutput *out)
{
    uint32_t sw_mask = read_pio(SW_ptr) & CHIP_SW_MASK;
    int chip_total = chip_value_from_switches(sw_mask);

    write_pio(LEDR_ptr, out->led_mask & CHIP_SW_MASK);
    write_sevenseg_decimal(out->sevenseg_value);

    /*
      Copy display text and change the end-of-game prompt so it matches
      the DE10 button controls.
    */
    char display_buf[512];
    strncpy(display_buf, out->lcd_text, sizeof(display_buf) - 1);
    display_buf[sizeof(display_buf) - 1] = '\0';

    char *play_again = strstr(display_buf, "Play again? (y/n)");
    if (play_again)
    {
        strcpy(play_again, "Press KEY3 to play again");
    }

    if (strcmp(last_lcd_text, display_buf) != 0)
    {
        printf("\n========== GAME DISPLAY ==========\n");
        printf("%s\n", display_buf);
        printf("==================================\n");
        printf("Controls: KEY0=PASS  KEY1=BET/CALL  KEY2=CHECK  KEY3=FOLD/PLAY AGAIN\n");
        printf("Chips:    SW0=$5  SW1=$10  SW2=$25  SW3=$50  SW4=$100\n");
        printf("Selected chip total: $%d\n\n", chip_total);
        fflush(stdout);

        strncpy(last_lcd_text, display_buf, sizeof(last_lcd_text) - 1);
        last_lcd_text[sizeof(last_lcd_text) - 1] = '\0';
    }
}

void hal_sleep_ms(int ms)
{
    usleep(ms * 1000);
}