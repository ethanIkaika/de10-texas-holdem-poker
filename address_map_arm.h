/* Memory */
#define DDR_BASE               0x00000000
#define DDR_SPAN               0x3FFFFFFF
#define A9_ONCHIP_BASE         0xFFFF0000
#define A9_ONCHIP_SPAN         0x0000FFFF
#define SDRAM_BASE             0xC0000000
#define SDRAM_SPAN             0x03FFFFFF
#define FPGA_ONCHIP_BASE       0xC8000000
#define FPGA_ONCHIP_SPAN       0x0003FFFF
#define FPGA_CHAR_BASE         0xC9000000
#define FPGA_CHAR_SPAN         0x00001FFF

/* Cyclone V FPGA devices */
#define LW_BRIDGE_BASE         0xFF200000
#define LW_BRIDGE_SPAN         0x00005000
#define LEDR_BASE              0x00000000
#define HEX3_HEX0_BASE         0x00000020
#define HEX5_HEX4_BASE         0x00000030
#define SW_BASE                0x00000040
#define KEY_BASE               0x00000050
#define JP1_BASE               0x00000060
#define JP2_BASE               0x00000070
#define PS2_BASE               0x00000100
#define PS2_DUAL_BASE          0x00000108
#define JTAG_UART_BASE         0x00001000
#define JTAG_UART_2_BASE       0x00001008
#define IrDA_BASE              0x00001020
#define TIMER0_BASE            0x00002000
#define TIMER1_BASE            0x00002020
#define AV_CONFIG_BASE         0x00002800
#define PIXEL_BUF_CTRL_BASE    0x00003020
#define CHAR_BUF_CTRL_BASE     0x00003030

/* Audio */
#define AUDIO_BASE             0x00003040

/* ADC */
#define ADC_BASE               0x00004000

/* HPS FPGA devices */
#define HPS_GPIO1_BASE         0xFF709000
#define HPS_GPIO1_SPAN         0x00001000
#define I2C0_BASE              0xFFC04000
#define I2C0_SPAN              0x00001000
#define I2C1_BASE              0xFFC05000
#define I2C1_SPAN              0x00001000
#define I2C2_BASE              0xFFC06000
#define I2C2_SPAN              0x00001000
#define I2C3_BASE              0xFFC07000
#define I2C3_SPAN              0x00001000
#define UART_BASE              0xFFC02000
#define UART_SPAN              0x00001000
#define SPIM0_BASE             0xFFF00000
#define SPIM0_SPAN             0x00001000
#define SPIM1_BASE             0xFFF01000
#define SPIM1_SPAN             0x00001000
#define SDMMC_BASE             0xFF704000
#define SDMMC_SPAN             0x00001000

/* FPGA on-chip RAM */
#define FPGA_ONCHIP_END        0xC803FFFF

/* Character buffer */
#define FPGA_CHAR_END          0xC9001FFF

/* VGA pixel buffer */
#define FPGA_PIXEL_BUF_BASE    0xC8000000
#define FPGA_PIXEL_BUF_SPAN    0x0003FFFF
#define FPGA_PIXEL_BUF_END     0xC803FFFF

/* VGA character buffer (memory-mapped) */
#define FPGA_CHAR_BUF_BASE     0xC9000000
#define FPGA_CHAR_BUF_SPAN     0x00001FFF
#define FPGA_CHAR_BUF_END      0xC9001FFF

/* SDRAM */
#define SDRAM_END              0xC3FFFFFF


/* Typical Avalon PIO register offsets (word offsets when using int* pointers) */
#define PIO_DATA        0    /* data register */
#define PIO_DIR         1    /* direction register (if implemented) */
#define PIO_IRQMASK     2    /* interrupt mask (if implemented) */
#define PIO_EDGECAP     3    /* edge capture (if implemented) */

/* Convenience: absolute LW-bridge address for a given FPGA peripheral base */
#define LW_ADDR(base)   (LW_BRIDGE_BASE + (base))

/* Betting-chip switch mask (SW0..SW4) */
#define CHIP_SW_MASK    0x1F  /* bits 0..4 */

/* VGA character buffer geometry (often used in lab examples) */
#define VGA_TEXT_COLS   80
#define VGA_TEXT_ROWS   60

/* Character buffer controller register offsets (word offsets, if used) */
#define CHAR_BUF_STATUS 0
#define CHAR_BUF_BASE   1

/* Altera interval timer register offsets (word offsets) */
#define TIMER_STATUS    0
#define TIMER_CONTROL   1
#define TIMER_PERIODL   2
#define TIMER_PERIODH   3
#define TIMER_SNAPL     4
#define TIMER_SNAPH     5

/* NOTE ABOUT THE DE10-STANDARD 128x64 DOT LCD:
 * The onboard 128x64 LCD is connected to the HPS via SPI + control GPIO pins.
 * It is NOT controlled through these FPGA LW-bridge addresses. For the LCD,
 * use a Linux SPI (spidev) driver layer (see lcd12864.[ch]).
 */