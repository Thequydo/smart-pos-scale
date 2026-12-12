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
    int32_t offset;
    float scale_factor;
} hx711_t;

esp_err_t hx711_init(hx711_t *dev, gpio_num_t dt, gpio_num_t sck, float scale_factor);

bool hx711_is_ready(hx711_t *dev);

int32_t hx711_read_raw(hx711_t *dev);

void hx711_tare(hx711_t *dev, int samples);

float hx711_get_units_kg(hx711_t *dev, int samples);

#ifdef __cplusplus
}
#endif

#endif
