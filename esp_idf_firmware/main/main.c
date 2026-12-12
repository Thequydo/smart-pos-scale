#include <stdio.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h"

#include "config.h"
#include "vietqr.h"
#include "qrcode.h"
#include "hx711.h"
#include "lcd_i2c.h"
#include "st7789.h"
#include "web_server.h"

static const char *TAG = "MAIN_APP";

typedef enum {
    EVENT_ENCODER_CW,
    EVENT_ENCODER_CCW,
    EVENT_BUTTON_CLICK,
    EVENT_BUTTON_LONG_PRESS,
    EVENT_WEIGHT_UPDATED
} app_event_type_t;

typedef struct {
    app_event_type_t type;
} app_event_t;

typedef enum {
    STATE_IDLE_WEIGHING,
    STATE_PAYMENT_QR
} system_state_t;

static system_state_t s_state = STATE_IDLE_WEIGHING;
static QueueHandle_t s_event_queue = NULL;
static hx711_t s_scale;

static int s_selected_product_idx = 0;
static float s_current_weight_kg = 0.0f;
static float s_locked_weight_kg = 0.0f;
static uint32_t s_locked_total_price = 0;
static uint32_t s_order_counter = 1000;
static int64_t s_payment_start_time_us = 0;
static char s_last_qr_payload[256] = "";
static bool s_has_lcd = false;

static void encoder_timer_cb(void *arg) {
    static const int8_t QEM[16] = {
        0, -1,  1,  0,
        1,  0,  0, -1,
       -1,  0,  0,  1,
        0,  1, -1,  0
    };
    static uint8_t prev_ab = 0x03;
    static int8_t accum = 0;

    uint8_t a = (uint8_t)gpio_get_level(PIN_ENCODER_CLK);
    uint8_t b = (uint8_t)gpio_get_level(PIN_ENCODER_DT);
    uint8_t ab = (a << 1) | b;

    if (ab != prev_ab) {
        accum += QEM[(prev_ab << 2) | ab];
        prev_ab = ab;

        if (ab == 0x03) {
            if (accum >= 2) {
                app_event_t evt = { .type = EVENT_ENCODER_CW };
                xQueueSend(s_event_queue, &evt, 0);
            } else if (accum <= -2) {
                app_event_t evt = { .type = EVENT_ENCODER_CCW };
                xQueueSend(s_event_queue, &evt, 0);
            }
            accum = 0;
        }
    }
}

static void button_task(void *pvParameters) {
    bool pressed = false;
    bool long_fired = false;
    int64_t press_start_us = 0;

    while (1) {
        int level = gpio_get_level(PIN_ENCODER_SW);
        int64_t now = esp_timer_get_time();

        if (level == 0) {
            if (!pressed) {
                pressed = true;
                long_fired = false;
                press_start_us = now;
            } else if (!long_fired && (now - press_start_us >= 1800000LL)) {
                long_fired = true;
                app_event_t evt = { .type = EVENT_BUTTON_LONG_PRESS };
                xQueueSend(s_event_queue, &evt, 0);
            }
        } else if (pressed) {
            pressed = false;
            if (!long_fired && (now - press_start_us >= 40000LL)) {
                app_event_t evt = { .type = EVENT_BUTTON_CLICK };
                xQueueSend(s_event_queue, &evt, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void weight_task(void *pvParameters) {
    ESP_LOGI(TAG, "Weight task bat dau chay...");
    float smoothed_kg = 0.0f;
    while (1) {
        float weight = hx711_get_units_kg(&s_scale, 5);

        if (weight < 0.003f) {
            smoothed_kg = 0.0f;
        } else {
            smoothed_kg = (smoothed_kg == 0.0f) ? weight : (0.65f * smoothed_kg + 0.35f * weight);
        }

        float display_kg = ((int)(smoothed_kg * 1000.0f + 0.5f)) * 0.001f;
        if (fabsf(display_kg - s_current_weight_kg) >= 0.0009f) {
            s_current_weight_kg = display_kg;
            if (s_state == STATE_IDLE_WEIGHING) {
                app_event_t evt = { .type = EVENT_WEIGHT_UPDATED };
                xQueueSend(s_event_queue, &evt, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void update_lcd_ui(void) {
    web_server_update_live(s_current_weight_kg,
                           CATALOG[s_selected_product_idx].web_name,
                           CATALOG[s_selected_product_idx].price_per_kg,
                           s_state == STATE_PAYMENT_QR);
    if (s_has_lcd) {
        char line0[32], line1[32];
        if (s_state == STATE_IDLE_WEIGHING) {
            snprintf(line0, sizeof(line0), "%02d:%-13.13s",
                     s_selected_product_idx + 1, CATALOG[s_selected_product_idx].name);
            uint32_t est = (uint32_t)(s_current_weight_kg * CATALOG[s_selected_product_idx].price_per_kg);
            snprintf(line1, sizeof(line1), "%.3fkg %7lud", s_current_weight_kg, (unsigned long)est);
        } else {
            snprintf(line0, sizeof(line0), "CHOT: %.3fkg", s_locked_weight_kg);
            snprintf(line1, sizeof(line1), "TIEN: %7lud", (unsigned long)s_locked_total_price);
        }
        lcd_i2c_line(0, line0);
        lcd_i2c_line(1, line1);
    }
}

static void system_hardware_init(void) {
    ESP_LOGI(TAG, "Dang khoi tao he thong phan cung...");

    s_has_lcd = (lcd_i2c_init(I2C_MASTER_PORT, PIN_LCD_SDA, PIN_LCD_SCL) == ESP_OK);
    if (s_has_lcd) {
        lcd_i2c_line(0, "POSEIDON POS");
        lcd_i2c_line(1, "Dang khoi dong..");
    }

    esp_err_t ret = st7789_init(TFT_SPI_HOST, PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Loi khoi tao TFT ST7789!");
    }
    st7789_show_welcome(MERCHANT_NAME);

    hx711_init(&s_scale, PIN_HX711_DT, PIN_HX711_SCK, LOADCELL_CALIBRATION_FACTOR);
    ESP_LOGI(TAG, "Cho 2s on dinh Loadcell roi Tare...");
    vTaskDelay(pdMS_TO_TICKS(2000));
    hx711_tare(&s_scale, 15);

    gpio_reset_pin(PIN_ENCODER_CLK);
    gpio_reset_pin(PIN_ENCODER_DT);
    gpio_reset_pin(PIN_ENCODER_SW);

    gpio_config_t enc_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << PIN_ENCODER_CLK),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE
    };
    gpio_config(&enc_conf);

    gpio_config_t dt_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << PIN_ENCODER_DT),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE
    };
    gpio_config(&dt_conf);

    gpio_config_t sw_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << PIN_ENCODER_SW),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE
    };
    gpio_config(&sw_conf);

    const esp_timer_create_args_t enc_timer_args = {
        .callback = &encoder_timer_cb,
        .name = "enc_qem"
    };
    esp_timer_handle_t enc_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&enc_timer_args, &enc_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(enc_timer, 1000));

    ESP_LOGI(TAG, "He thong San sang phuc vu!");
}

void app_main(void) {
    ESP_LOGI(TAG, "=== SMART POS SCALE POSEIDON (ESP-IDF C) ===");

#if TFT_TEST_ONLY
    ESP_LOGI(TAG, "=== CHE DO TEST RIENG MAN HINH TFT (DO -> XANH LA -> XANH DUONG) ===");
    st7789_init(TFT_SPI_HOST, PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
    while (1) {
        st7789_fill_screen(COLOR_RED);
        vTaskDelay(pdMS_TO_TICKS(800));
        st7789_fill_screen(COLOR_GREEN);
        vTaskDelay(pdMS_TO_TICKS(800));
        st7789_fill_screen(COLOR_BLUE);
        vTaskDelay(pdMS_TO_TICKS(800));
    }
#endif

    s_event_queue = xQueueCreate(16, sizeof(app_event_t));

    system_hardware_init();

    web_server_init();
    s_order_counter = web_server_last_order_id();

    update_lcd_ui();

    xTaskCreate(weight_task, "weight_task", 4096, NULL, 5, NULL);
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);

    app_event_t evt;
    while (1) {
        if (xQueueReceive(s_event_queue, &evt, pdMS_TO_TICKS(100)) == pdTRUE) {
            switch (evt.type) {
                case EVENT_ENCODER_CW:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        s_selected_product_idx = (s_selected_product_idx + 1) % TOTAL_PRODUCTS;
                        update_lcd_ui();
                        st7789_show_product(s_selected_product_idx, TOTAL_PRODUCTS,
                                            CATALOG[s_selected_product_idx].name,
                                            CATALOG[s_selected_product_idx].price_per_kg);
                    }
                    break;

                case EVENT_ENCODER_CCW:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        s_selected_product_idx = (s_selected_product_idx - 1 + TOTAL_PRODUCTS) % TOTAL_PRODUCTS;
                        update_lcd_ui();
                        st7789_show_product(s_selected_product_idx, TOTAL_PRODUCTS,
                                            CATALOG[s_selected_product_idx].name,
                                            CATALOG[s_selected_product_idx].price_per_kg);
                    }
                    break;

                case EVENT_WEIGHT_UPDATED:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        update_lcd_ui();
                    }
                    break;

                case EVENT_BUTTON_CLICK:
                    if (s_state == STATE_IDLE_WEIGHING) {

                        s_locked_weight_kg = s_current_weight_kg;

                        if (s_locked_weight_kg < 0.005f) {

                            ESP_LOGW(TAG, "Khong the chot don: Chua co hang tren can!");
                        } else {

                            uint32_t raw_total = (uint32_t)(s_locked_weight_kg * CATALOG[s_selected_product_idx].price_per_kg);
                            s_locked_total_price = ((raw_total + 500) / 1000) * 1000;
                            if (s_locked_total_price == 0) s_locked_total_price = 1000;

                            s_order_counter++;
                            char order_desc[56];
                            snprintf(order_desc, sizeof(order_desc), "Khach chuyen tien %.2fkg %.14s",
                                     s_locked_weight_kg, CATALOG[s_selected_product_idx].name);

                            vietqr_generate(s_last_qr_payload, sizeof(s_last_qr_payload),
                                            BANK_BIN, BANK_ACCOUNT_NUM,
                                            s_locked_total_price, order_desc);

                            ESP_LOGI(TAG, "VietQR Payload: %s", s_last_qr_payload);

                            st7789_show_vietqr(s_last_qr_payload,
                                              CATALOG[s_selected_product_idx].name,
                                              s_locked_weight_kg,
                                              s_locked_total_price);

                            s_state = STATE_PAYMENT_QR;
                            update_lcd_ui();

                            s_payment_start_time_us = esp_timer_get_time();
                        }

                    } else if (s_state == STATE_PAYMENT_QR) {

                        if (esp_timer_get_time() - s_payment_start_time_us < 1500000LL) {
                            break;
                        }

                        web_server_record_order(s_order_counter,
                                                CATALOG[s_selected_product_idx].web_name,
                                                s_locked_weight_kg,
                                                CATALOG[s_selected_product_idx].price_per_kg,
                                                s_locked_total_price);

                        if (s_has_lcd) {
                            lcd_i2c_line(0, "THANH TOAN XONG!");
                            char done_line[32];
                            snprintf(done_line, sizeof(done_line), "+%lu VND", (unsigned long)s_locked_total_price);
                            lcd_i2c_line(1, done_line);
                        }
                        st7789_show_payment_success(s_locked_total_price);
                        vTaskDelay(pdMS_TO_TICKS(5000));

                        st7789_show_welcome(MERCHANT_NAME);

                        s_state = STATE_IDLE_WEIGHING;
                        update_lcd_ui();
                        ESP_LOGI(TAG, "Da hoan tat don hang! San sang don luot khach moi.");
                    }
                    break;

                case EVENT_BUTTON_LONG_PRESS:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        ESP_LOGI(TAG, "Nhan giu Encoder -> Tru bi (Tare) ve 0.000 kg...");
                        if (s_has_lcd) {
                            lcd_i2c_line(0, "DANG TRU BI...");
                            lcd_i2c_line(1, "TARE -> 0.000 kg");
                        }
                        hx711_tare(&s_scale, 10);
                        s_current_weight_kg = 0.0f;
                        update_lcd_ui();
                    }
                    break;

                default:
                    break;
            }
        }

        if (s_state == STATE_PAYMENT_QR) {
            int64_t elapsed_us = esp_timer_get_time() - s_payment_start_time_us;
            if (elapsed_us > 120000000LL) {
                ESP_LOGI(TAG, "Het gio thanh toan (Timeout 60s), tro ve man hinh cho.");
                st7789_show_welcome(MERCHANT_NAME);
                s_state = STATE_IDLE_WEIGHING;
                update_lcd_ui();
            }
        }
    }
}
