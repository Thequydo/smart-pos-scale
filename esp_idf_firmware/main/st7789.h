#ifndef ST7789_H
#define ST7789_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "qrcode.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "config.h"

#define ST7789_WIDTH        240
#define ST7789_HEIGHT       240

#define COLOR_BLACK         0x0000
#define COLOR_WHITE         0xFFFF
#define COLOR_RED           0xF800
#define COLOR_GREEN         0x07E0
#define COLOR_BLUE          0x001F
#define COLOR_CYAN          0x07FF
#define COLOR_YELLOW        0xFFE0
#define COLOR_MAGENTA       0xF81F
#define COLOR_DARKBLUE      0x0113
#define COLOR_LIGHTGREY     0xCE79
#define COLOR_DARKGREY      0x4208

esp_err_t st7789_init(spi_host_device_t host, gpio_num_t sck, gpio_num_t mosi,
                      gpio_num_t cs, gpio_num_t dc, gpio_num_t rst);

void st7789_fill_screen(uint16_t color);

void st7789_fill_rect(int x, int y, int w, int h, uint16_t color);

void st7789_draw_string(int x, int y, const char *str, uint16_t fg, uint16_t bg, int scale);

void st7789_draw_qr(QRCode *qrcode, int start_x, int start_y, int scale);

void st7789_draw_rgb565_image(const uint16_t *img_data);

void st7789_show_welcome(const char *store_name);

void st7789_show_product(int index, int total, const char *product_name, uint32_t price_per_kg);

void st7789_show_vietqr(const char *qr_data, const char *product_name, float weight_kg, uint32_t total_price);

void st7789_show_payment_success(uint32_t total_price);

#ifdef __cplusplus
}
#endif

#endif
