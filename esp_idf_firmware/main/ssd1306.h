#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/i2c.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SSD1306_WIDTH       128
#define SSD1306_HEIGHT      64
#define SSD1306_I2C_ADDR    0x3C

/**
 * @brief Khởi tạo giao tiếp I2C Master và cấu hình màn hình OLED SSD1306
 */
esp_err_t ssd1306_init(i2c_port_t port, gpio_num_t sda, gpio_num_t scl);

/**
 * @brief Xóa toàn bộ bộ đệm khung (Frame buffer)
 */
void ssd1306_clear(void);

/**
 * @brief Vẽ một điểm ảnh (Pixel) lên bộ đệm
 */
void ssd1306_draw_pixel(int x, int y, bool on);

/**
 * @brief Vẽ một đường kẻ ngang
 */
void ssd1306_draw_hline(int x, int y, int w);

/**
 * @brief Vẽ chuỗi ký tự ASCII kích thước 8x8
 */
void ssd1306_draw_string(int x, int y, const char *str, bool invert);

/**
 * @brief Vẽ chuỗi ký tự kích thước lớn phóng to 2x (16x16) cho số cân nặng
 */
void ssd1306_draw_string_large(int x, int y, const char *str);

/**
 * @brief Vẽ mã QR Code lên màn hình OLED (dùng khi test chỉ với 1 màn hình OLED)
 */
void ssd1306_draw_qr(const char *qr_data, int start_x, int start_y);

/**
 * @brief Đẩy toàn bộ bộ đệm khung (1024 bytes) ra màn hình qua I2C
 */
esp_err_t ssd1306_update(void);

#ifdef __cplusplus
}
#endif

#endif // SSD1306_H
