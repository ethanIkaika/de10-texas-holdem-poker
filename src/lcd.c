#include "../include/lcd.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/* ============================================================
   GPIO Helpers (Sysfs)
   ============================================================ */

static bool gpio_write_str(const char *path, const char *value)
{
    int fd = open(path, O_WRONLY);
    if (fd < 0) return false;

    ssize_t n = write(fd, value, strlen(value));
    close(fd);
    return n == (ssize_t)strlen(value);
}

static bool gpio_export(int gpio)
{
    if (gpio < 0) return true;

    char buf[32];
    snprintf(buf, sizeof(buf), "%d", gpio);

    return gpio_write_str("/sys/class/gpio/export", buf) || errno == EBUSY;
}

static bool gpio_unexport(int gpio)
{
    if (gpio < 0) return true;

    char buf[32];
    snprintf(buf, sizeof(buf), "%d", gpio);

    return gpio_write_str("/sys/class/gpio/unexport", buf);
}

static bool gpio_set_output(int gpio)
{
    if (gpio < 0) return true;

    char path[128];
    snprintf(path, sizeof(path),
             "/sys/class/gpio/gpio%d/direction", gpio);

    return gpio_write_str(path, "out");
}

static bool gpio_set_value(int gpio, int value)
{
    if (gpio < 0) return true;

    char path[128], buf[8];

    snprintf(path, sizeof(path),
             "/sys/class/gpio/gpio%d/value", gpio);

    snprintf(buf, sizeof(buf), "%d", value ? 1 : 0);

    return gpio_write_str(path, buf);
}

/* ============================================================
   SPI Handling
   ============================================================ */

static int spi_fd = -1;

static bool spi_open(void)
{
    spi_fd = open(LCD_SPI_DEVICE, O_RDWR);
    if (spi_fd < 0)
    {
        perror("LCD: Failed to open SPI device");
        return false;
    }

    uint8_t mode = SPI_MODE_0;
    uint8_t bits = 8;
    uint32_t speed = LCD_SPI_SPEED;

    ioctl(spi_fd, SPI_IOC_WR_MODE, &mode);
    ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);

    return true;
}

static void spi_close_device(void)
{
    if (spi_fd >= 0)
    {
        close(spi_fd);
        spi_fd = -1;
    }
}

static bool spi_write_bytes(const uint8_t *data, size_t len)
{
    if (spi_fd < 0) return false;

    ssize_t n = write(spi_fd, data, len);
    return n == (ssize_t)len;
}

/* ============================================================
   LCD Control (Command/Data)
   ============================================================ */

static bool lcd_send_command(uint8_t cmd)
{
    if (!gpio_set_value(LCD_GPIO_DC, 0))
        return false;

    return spi_write_bytes(&cmd, 1);
}

static bool lcd_send_data(const uint8_t *data, size_t len)
{
    if (!gpio_set_value(LCD_GPIO_DC, 1))
        return false;

    return spi_write_bytes(data, len);
}

/* ============================================================
   Public API
   ============================================================ */

bool lcd_init(void)
{
    /* Setup GPIO pins */
    gpio_export(LCD_GPIO_DC);
    gpio_export(LCD_GPIO_RST);

    gpio_set_output(LCD_GPIO_DC);
    gpio_set_output(LCD_GPIO_RST);

    /* Open SPI */
    if (!spi_open())
        return false;

    /* Hardware Reset */
    if (LCD_GPIO_RST >= 0)
    {
        gpio_set_value(LCD_GPIO_RST, 0);
        usleep(10000);
        gpio_set_value(LCD_GPIO_RST, 1);
        usleep(10000);
    }

    /* TODO:
       Insert actual LCD controller initialization sequence here
       once controller type is confirmed.
    */

    return true;
}

void lcd_shutdown(void)
{
    spi_close_device();

    gpio_unexport(LCD_GPIO_DC);
    gpio_unexport(LCD_GPIO_RST);
}

bool lcd_clear(void)
{
    /* TODO:
       Implement full-screen clear based on LCD controller.
       For now this is safe placeholder behavior.
    */
    return true;
}

bool lcd_write_lines(const char *l1,
                     const char *l2,
                     const char *l3,
                     const char *l4)
{
    /* Placeholder: prints to console so you can debug */

    printf("\n[LCD OUTPUT]\n");
    printf("%s\n", l1 ? l1 : "");
    printf("%s\n", l2 ? l2 : "");
    printf("%s\n", l3 ? l3 : "");
    printf("%s\n", l4 ? l4 : "");

    /*
      TODO:
      Convert ASCII text into bitmap font
      Send pages/columns via lcd_send_command()
      Send pixel data via lcd_send_data()
    */

    return true;
}