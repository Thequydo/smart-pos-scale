#include "hx711.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdlib.h>

static const char *TAG = "HX711";

esp_err_t hx711_init(hx711_t *dev, gpio_num_t dt, gpio_num_t sck, float scale_factor) {
    if (!dev) return ESP_ERR_INVALID_ARG;
    dev->dt_pin = dt;
    dev->sck_pin = sck;
    dev->offset = 0;
    dev->scale_factor = (scale_factor != 0.0f) ? scale_factor : 1.0f;

    // Cấu hình chân DT là Input
    gpio_config_t io_conf_dt = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << dt),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };
    gpio_config(&io_conf_dt);

    // Cấu hình chân SCK là Output, đưa về LOW và chờ HX711 ổn định (450ms)
    gpio_config_t io_conf_sck = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << sck),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };
    gpio_config(&io_conf_sck);
    gpio_set_level(sck, 0);
    vTaskDelay(pdMS_TO_TICKS(450));

    ESP_LOGI(TAG, "HX711 khoi tao thanh cong: DT=%d, SCK=%d", dt, sck);
    return ESP_OK;
}

bool hx711_is_ready(hx711_t *dev) {
    return gpio_get_level(dev->dt_pin) == 0;
}

static portMUX_TYPE s_hx711_mux = portMUX_INITIALIZER_UNLOCKED;

int32_t hx711_read_raw(hx711_t *dev) {
    for (int attempt = 0; attempt < 3; attempt++) {
        // Chờ DT xuống LOW (tối đa ~550ms)
        int timeout_ticks = 55;
        while (!hx711_is_ready(dev) && timeout_ticks > 0) {
            vTaskDelay(1);
            timeout_ticks--;
        }
        if (timeout_ticks <= 0) {
            ESP_LOGW(TAG, "Timeout cho HX711!");
            return dev->offset;
        }

        uint32_t value = 0;

        portENTER_CRITICAL(&s_hx711_mux);
        for (int i = 0; i < 24; i++) {
            gpio_set_level(dev->sck_pin, 1);
            esp_rom_delay_us(10);
            value = (value << 1) | (uint32_t)gpio_get_level(dev->dt_pin);
            gpio_set_level(dev->sck_pin, 0);
            esp_rom_delay_us(10);
        }

        // Xung thứ 25 để đặt Gain = 128 cho chu kỳ mới
        gpio_set_level(dev->sck_pin, 1);
        esp_rom_delay_us(10);
        gpio_set_level(dev->sck_pin, 0);
        esp_rom_delay_us(10);
        portEXIT_CRITICAL(&s_hx711_mux);

        // Chỉ loại bỏ giá trị bão hòa (0, 0x7FFFFF, 0x800000)
        if (value == 0 || value == 0x7FFFFF || value == 0x800000) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        // Mở rộng dấu 24-bit bù hai
        if (value & 0x800000) {
            value |= 0xFF000000;
        }
        return (int32_t)value;
    }
    return dev->offset;
}

// Hàm sắp xếp mảng nhỏ để lấy trung vị (Median filter)
static void sort_array(int32_t *arr, int n) {
    for (int i = 1; i < n; i++) {
        int32_t key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

void hx711_tare(hx711_t *dev, int samples) {
    if (samples < 3) samples = 5;
    if (samples > 15) samples = 15;

    // Đọc bỏ 2 mẫu đầu cho ổn định
    hx711_read_raw(dev);
    hx711_read_raw(dev);

    int32_t buffer[15];
    for (int i = 0; i < samples; i++) {
        buffer[i] = hx711_read_raw(dev);
    }

    // Dùng trung vị để loại bỏ xung nhiễu khi Tare
    sort_array(buffer, samples);
    dev->offset = buffer[samples / 2];
    ESP_LOGI(TAG, "Da Tare he thong! Offset: %ld", (long)dev->offset);
}

float hx711_get_units_kg(hx711_t *dev, int samples) {
    if (samples < 5) samples = 5;
    if (samples > 15) samples = 15;

    int32_t buffer[15];
    for (int i = 0; i < samples; i++) {
        buffer[i] = hx711_read_raw(dev);
    }

    // Sắp xếp và lấy trung bình 3 mẫu giữa (Trimmed Mean - bỏ nhiễu đột biến)
    sort_array(buffer, samples);
    int mid = samples / 2;
    int64_t sum = (int64_t)buffer[mid - 1] + buffer[mid] + buffer[mid + 1];
    int32_t clean_raw = (int32_t)(sum / 3);

    int32_t net = clean_raw - dev->offset;
    float grams = (float)net / dev->scale_factor;
    if (grams < 0.0f) grams = -grams; // Chấp nhận cả 2 chiều lực khi test

    ESP_LOGI(TAG, "raw=%ld, offset=%ld, grams=%.1f",
             (long)clean_raw, (long)dev->offset, grams);

    if (grams < 4.0f) grams = 0.0f; // Vùng chết chống trôi < 4g

    // Làm tròn bước 5g (0.005 kg) cho số hiển thị đứng yên như cân siêu thị
    int rounded_5g = ((int)((grams + 2.5f) / 5.0f)) * 5;
    return (float)rounded_5g / 1000.0f;
}
