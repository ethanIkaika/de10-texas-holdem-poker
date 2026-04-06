#ifndef LCD_H
#define LCD_H

#include <stdbool.h>
#include <stddef.h>


/* Default SPI device (verify on board using: ls /dev/spidev*) */
#define LCD_SPI_DEVICE   "/dev/spidev0.0"
#define LCD_SPI_SPEED    8000000   /* 8 MHz safe starting speed */


#define LCD_GPIO_DC   (-1)
#define LCD_GPIO_RST  (-1)

/* Public API */
bool lcd_init(void);
void lcd_shutdown(void);

bool lcd_clear(void);

/* Write up to 4 lines of text (placeholder text rendering) */
bool lcd_write_lines(const char *l1,
                     const char *l2,
                     const char *l3,
                     const char *l4);

#endif