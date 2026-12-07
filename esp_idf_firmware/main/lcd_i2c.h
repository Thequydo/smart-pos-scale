#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Tự động dò địa chỉ PCF8574 (0x27 hoặc 0x3F) và khởi tạo LCD 1602/2004
 */
esp_err_t lcd_i2c_init(i2c_port_t port, gpio_num_t sda, gpio_num_t scl);

void lcd_i2c_clear(void);
void lcd_i2c_set_cursor(uint8_t row, uint8_t col);
void lcd_i2c_print(const char *str);
void lcd_i2c_line(uint8_t row, const char *text);

#ifdef __cplusplus
}
#endif

#endif // LCD_I2C_H
