#ifndef HX711_H
#define HX711_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    gpio_num_t dt_pin;
    gpio_num_t sck_pin;
    int32_t offset;         // Giá trị offset tare (khi đĩa cân trống)
    float scale_factor;     // Hệ số chia (ADC units / gram)
} hx711_t;

/**
 * @brief Khởi tạo module ADC HX711 trên ESP-IDF
 */
esp_err_t hx711_init(hx711_t *dev, gpio_num_t dt, gpio_num_t sck, float scale_factor);

/**
 * @brief Kiểm tra cảm biến đã sẵn sàng xuất dữ liệu chưa (chân DT kéo xuống LOW)
 */
bool hx711_is_ready(hx711_t *dev);

/**
 * @brief Đọc giá trị thô 24-bit từ HX711 (Channel A, Gain 128)
 */
int32_t hx711_read_raw(hx711_t *dev);

/**
 * @brief Tự động trừ bì (Tare) trọng lượng đĩa cân về 0
 */
void hx711_tare(hx711_t *dev, int samples);

/**
 * @brief Đọc khối lượng thực tế (đơn vị: Kilogram - kg) với bộ lọc trung vị chống rung
 */
float hx711_get_units_kg(hx711_t *dev, int samples);

#ifdef __cplusplus
}
#endif

#endif // HX711_H
