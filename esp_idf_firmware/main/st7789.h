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

// Bảng màu 16-bit RGB565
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

/**
 * @brief Khởi tạo phần cứng SPI Master và màn hình màu TFT ST7789 1.54 inch (240x240)
 */
esp_err_t st7789_init(spi_host_device_t host, gpio_num_t sck, gpio_num_t mosi, 
                      gpio_num_t cs, gpio_num_t dc, gpio_num_t rst);

/**
 * @brief Tô màu toàn bộ màn hình
 */
void st7789_fill_screen(uint16_t color);

/**
 * @brief Vẽ hình chữ nhật đặc với màu xác định
 */
void st7789_fill_rect(int x, int y, int w, int h, uint16_t color);

/**
 * @brief Vẽ chuỗi ký tự ASCII trên màn hình TFT kèm phóng to font
 */
void st7789_draw_string(int x, int y, const char *str, uint16_t fg, uint16_t bg, int scale);

/**
 * @brief Vẽ ma trận QR Code trực tiếp lên màn hình TFT ST7789
 */
void st7789_draw_qr(QRCode *qrcode, int start_x, int start_y, int scale);

/**
 * @brief Vẽ ảnh RGB565 (byte-swapped) toàn màn hình 240x240 lên TFT ST7789
 */
void st7789_draw_rgb565_image(const uint16_t *img_data);

/**
 * @brief Hiển thị màn hình chờ chào đón khách hàng (Standby Welcome Screen)
 */
void st7789_show_welcome(const char *store_name);

/**
 * @brief Hiển thị khung 1 sản phẩm (icon minh họa + tên + đơn giá) khi xoay Encoder
 */
void st7789_show_product(int index, int total, const char *product_name, uint32_t price_per_kg);

/**
 * @brief Hiển thị màn hình chốt thanh toán: Mã VietQR động to rõ + Tổng tiền
 */
void st7789_show_vietqr(const char *qr_data, const char *product_name, float weight_kg, uint32_t total_price);

/**
 * @brief Hiển thị màn hình thông báo thanh toán thành công trên TFT
 */
void st7789_show_payment_success(uint32_t total_price);

#ifdef __cplusplus
}
#endif

#endif // ST7789_H
