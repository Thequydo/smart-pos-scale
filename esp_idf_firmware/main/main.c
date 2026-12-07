/**
 * =========================================================================================
 * HE THONG CAN TINH TIEN BAN LE THONG MINH TICH HOP THANH TOAN DONG VIETQR (ESP-IDF C)
 * MON HOC: KY THUAT VI XU LY / HE THONG NHUNG - KHOA DIEN TU VIEN THONG (DUT)
 * NHOM THUC HIEN: POSEIDON (5 THANH VIEN)
 * GIANG VIEN HUONG DAN: THAY VIET
 * 
 * NEN TANG: ESP-IDF (C Source Code)
 * CHIP: ESP32-C3 SuperMini (RISC-V Single Core 160MHz)
 * =========================================================================================
 */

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
#include "ssd1306.h"
#include "lcd_i2c.h"
#include "st7789.h"
#include "web_server.h"

static const char *TAG = "MAIN_APP";

// --- DINH NGHIA SU KIEN TRONG HE THONG ---
typedef enum {
    EVENT_ENCODER_CW,       // Xoay theo chieu kim dong ho
    EVENT_ENCODER_CCW,      // Xoay nguoc chieu kim dong ho
    EVENT_BUTTON_CLICK,     // An nha nhanh nut OK (< 1.8s)
    EVENT_BUTTON_LONG_PRESS,// Nhan giu nut OK (>= 1.8s) de Tare ve 0
    EVENT_WEIGHT_UPDATED    // Co cap nhat khoi luong moi
} app_event_type_t;

typedef struct {
    app_event_type_t type;
} app_event_t;

// --- TRANG THAI HE THONG (FINITE STATE MACHINE) ---
typedef enum {
    STATE_IDLE_WEIGHING,    // Dang can hang va xoay chon mat hang
    STATE_PAYMENT_QR        // Da an OK -> Dong bang khoi luong, hien thi VietQR tren TFT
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
static bool s_has_oled = false;

// --- PHAT AM THANH BUZZER ---
static void buzzer_beep(int duration_ms, int count) {
    if (PIN_BUZZER == GPIO_NUM_NC) return;
    for (int i = 0; i < count; i++) {
        gpio_set_level(PIN_BUZZER, 0); // Active LOW
        vTaskDelay(pdMS_TO_TICKS(duration_ms));
        gpio_set_level(PIN_BUZZER, 1);
        if (count > 1) {
            vTaskDelay(pdMS_TO_TICKS(70));
        }
    }
}

// --- BO GIAL MA QUADRATURE 1kHz CHO ROTARY ENCODER (CHONG NHIEU TUYET DOI) ---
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

        // Chi chot 1 nac khi ve dung trang thai nghi (11) va du buoc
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

// --- TASK DOC NUT NHAN ENCODER (PHAN BIET NHAN NHANH & NHAN GIU 1.8s DE TARE) ---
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

// --- TASK DOC LOADCELL DINH KY ---
static void weight_task(void *pvParameters) {
    ESP_LOGI(TAG, "Weight task bat dau chay...");
    float smoothed_kg = 0.0f;
    while (1) {
        float weight = hx711_get_units_kg(&s_scale, 5);
        // Bộ lọc mượt EMA: giảm giật số khi tay ấn rung
        if (weight < 0.003f) {
            smoothed_kg = 0.0f;
        } else {
            smoothed_kg = (smoothed_kg == 0.0f) ? weight : (0.65f * smoothed_kg + 0.35f * weight);
        }
        // Làm tròn đến 1g (3 chữ số thập phân: 0.001 kg) để hiển thị trên LCD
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

// --- CAP NHAT GIAO DIEN NGUOI BAN (TU DONG HO TRO CA OLED 0.96" VA LCD 1602/2004 I2C) ---
static void update_oled_ui(void) {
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

    if (!s_has_oled) return;
    ssd1306_clear();

    if (s_state == STATE_IDLE_WEIGHING) {
#if TEST_OLED_ONLY
        // Chi hien thi ma VietQR can giua man hinh OLED 0.96"
        char idle_qr[256];
        vietqr_generate(idle_qr, sizeof(idle_qr), BANK_BIN, BANK_ACCOUNT_NUM, 0, "POSEIDON");
        ssd1306_draw_qr(idle_qr, -1, -1);
#else
        // Tiêu đề
        ssd1306_draw_string(4, 0, ">> POS SCALE <<", false);
        ssd1306_draw_hline(0, 10, 128);

        // Mặt hàng đang chọn
        char str_prod[32];
        snprintf(str_prod, sizeof(str_prod), "[%02d] %s", 
                 s_selected_product_idx + 1, CATALOG[s_selected_product_idx].name);
        ssd1306_draw_string(0, 14, str_prod, false);

        // Đơn giá
        char str_price[32];
        snprintf(str_price, sizeof(str_price), "Gia: %lu d/kg", 
                 (unsigned long)CATALOG[s_selected_product_idx].price_per_kg);
        ssd1306_draw_string(0, 26, str_price, false);

        // Khối lượng thực tế cỡ lớn
        char str_wt[16];
        snprintf(str_wt, sizeof(str_wt), "%.3f kg", s_current_weight_kg);
        ssd1306_draw_string_large(10, 38, str_wt);

        // Tiền tạm tính
        uint32_t est_price = (uint32_t)(s_current_weight_kg * CATALOG[s_selected_product_idx].price_per_kg);
        char str_est[32];
        snprintf(str_est, sizeof(str_est), "Tam: %lu VND", (unsigned long)est_price);
        ssd1306_draw_string(0, 56, str_est, false);
#endif

    } else if (s_state == STATE_PAYMENT_QR) {
#if TEST_OLED_ONLY
        // Chi hien thi ma VietQR dong can giua man hinh OLED 0.96"
        ssd1306_draw_qr(s_last_qr_payload, -1, -1);
#else
        ssd1306_draw_string(10, 2, "** DA CHOT DON **", false);
        ssd1306_draw_hline(0, 12, 128);

        char str_prod[32];
        snprintf(str_prod, sizeof(str_prod), "SP: %s", CATALOG[s_selected_product_idx].name);
        ssd1306_draw_string(0, 18, str_prod, false);

        char str_wt[32];
        snprintf(str_wt, sizeof(str_wt), "KL: %.3f kg", s_locked_weight_kg);
        ssd1306_draw_string(0, 30, str_wt, false);

        char str_tot[32];
        snprintf(str_tot, sizeof(str_tot), "%lu d", (unsigned long)s_locked_total_price);
        ssd1306_draw_string_large(10, 44, str_tot);
#endif
    }

    ssd1306_update();
}

// --- KHOI TAO PHAN CUNG HE THONG ---
static void system_hardware_init(void) {
    ESP_LOGI(TAG, "Dang khoi tao he thong phan cung...");

    // 1. Cấu hình GPIO Buzzer (neu co su dung)
#if PIN_BUZZER >= 0
    gpio_config_t buzzer_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << PIN_BUZZER),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };
    gpio_config(&buzzer_conf);
    gpio_set_level(PIN_BUZZER, 1); // Tắt buzzer ban đầu
#endif

    // 2. Tu dong do & khoi tao man hinh mat truoc (LCD 1602/2004 I2C va/hoac OLED 0.96")
    s_has_lcd = (lcd_i2c_init(I2C_MASTER_PORT, PIN_OLED_SDA, PIN_OLED_SCL) == ESP_OK);
    if (s_has_lcd) {
        lcd_i2c_line(0, "POSEIDON POS");
        lcd_i2c_line(1, "Dang khoi dong..");
    }
    // Kiem tra xem co OLED 0.3C khong (tren IO6/IO7)
    s_has_oled = (ssd1306_init(I2C_MASTER_PORT, PIN_OLED_2_SDA, PIN_OLED_2_SCL) == ESP_OK);

#if !TEST_OLED_ONLY
    // 3. Khởi tạo TFT 2.8 inch ST7789 (SPI)
    esp_err_t ret = st7789_init(TFT_SPI_HOST, PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Loi khoi tao TFT ST7789!");
    }
    st7789_show_welcome(MERCHANT_NAME);
#endif

    // 4. Khởi tạo Loadcell HX711 (cho 2s on dinh nhu code tham khao roi moi Tare)
    hx711_init(&s_scale, PIN_HX711_DT, PIN_HX711_SCK, LOADCELL_CALIBRATION_FACTOR);
    ESP_LOGI(TAG, "Cho 2s on dinh Loadcell roi Tare...");
    vTaskDelay(pdMS_TO_TICKS(2000));
    hx711_tare(&s_scale, 15); // Đọc 15 mẫu lấy trung vị để lấy điểm 0 chuẩn xác

    // 5. Cấu hình Rotary Encoder & Nút nhấn OK (tach IO18/IO19 khoi USB pad neu dung)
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

    // Khoi dong timer 1ms doc Quadrature chong nhieu cho Encoder
    const esp_timer_create_args_t enc_timer_args = {
        .callback = &encoder_timer_cb,
        .name = "enc_qem"
    };
    esp_timer_handle_t enc_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&enc_timer_args, &enc_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(enc_timer, 1000)); // 1000 us = 1 kHz

    // Kêu 2 tiếng ngắn báo hiệu khởi động hoàn tất
    buzzer_beep(80, 2);
    ESP_LOGI(TAG, "He thong San sang phuc vu!");
}

// --- HAM CHINH CHUONG TRINH ESP-IDF ---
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

    // Tạo hàng đợi sự kiện FreeRTOS
    s_event_queue = xQueueCreate(16, sizeof(app_event_t));

    // Khởi tạo phần cứng
    system_hardware_init();

    // Khởi tạo Wi-Fi SoftAP + Web Server quản trị bán hàng (http://192.168.4.1)
    web_server_init();
    s_order_counter = web_server_last_order_id();

    // Vẽ giao diện ban đầu
    update_oled_ui();

    // Tạo FreeRTOS task đọc cân nặng & đọc nút nhấn Encoder
    xTaskCreate(weight_task, "weight_task", 4096, NULL, 5, NULL);
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);

    // VÒNG LẶP CHÍNH XỬ LÝ SỰ KIỆN (FSM LOOP)
    app_event_t evt;
    while (1) {
        if (xQueueReceive(s_event_queue, &evt, pdMS_TO_TICKS(100)) == pdTRUE) {
            switch (evt.type) {
                case EVENT_ENCODER_CW:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        s_selected_product_idx = (s_selected_product_idx + 1) % TOTAL_PRODUCTS;
                        update_oled_ui();
#if !TEST_OLED_ONLY
                        st7789_show_product(s_selected_product_idx, TOTAL_PRODUCTS,
                                            CATALOG[s_selected_product_idx].name,
                                            CATALOG[s_selected_product_idx].price_per_kg);
#endif
                    }
                    break;

                case EVENT_ENCODER_CCW:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        s_selected_product_idx = (s_selected_product_idx - 1 + TOTAL_PRODUCTS) % TOTAL_PRODUCTS;
                        update_oled_ui();
#if !TEST_OLED_ONLY
                        st7789_show_product(s_selected_product_idx, TOTAL_PRODUCTS,
                                            CATALOG[s_selected_product_idx].name,
                                            CATALOG[s_selected_product_idx].price_per_kg);
#endif
                    }
                    break;

                case EVENT_WEIGHT_UPDATED:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        update_oled_ui();
                    }
                    break;

                case EVENT_BUTTON_CLICK:
                    if (s_state == STATE_IDLE_WEIGHING) {
                        // Người bán ấn "OK" để chốt hàng & chuyển sang thanh toán VietQR
                        s_locked_weight_kg = s_current_weight_kg;

                        if (s_locked_weight_kg < 0.005f) {
                            // Chưa đặt đồ lên đĩa cân -> Bíp 3 tiếng cảnh báo
                            buzzer_beep(50, 3);
                            ESP_LOGW(TAG, "Khong the chot don: Chua co hang tren can!");
                        } else {
                            // Tính tổng tiền & làm tròn đến 1000đ
                            uint32_t raw_total = (uint32_t)(s_locked_weight_kg * CATALOG[s_selected_product_idx].price_per_kg);
                            s_locked_total_price = ((raw_total + 500) / 1000) * 1000;
                            if (s_locked_total_price == 0) s_locked_total_price = 1000;

                            s_order_counter++;
                            char order_desc[56];
                            snprintf(order_desc, sizeof(order_desc), "Khach chuyen tien %.2fkg %.14s",
                                     s_locked_weight_kg, CATALOG[s_selected_product_idx].name);

                            // Sinh chuỗi VietQR chuẩn EMVCo hoàn toàn Offline
                            vietqr_generate(s_last_qr_payload, sizeof(s_last_qr_payload), 
                                            BANK_BIN, BANK_ACCOUNT_NUM, 
                                            s_locked_total_price, order_desc);
                            
                            ESP_LOGI(TAG, "VietQR Payload: %s", s_last_qr_payload);

#if !TEST_OLED_ONLY
                            // Hiển thị mã VietQR và tiền lên TFT 2.8 inch cho khách
                            st7789_show_vietqr(s_last_qr_payload, 
                                              CATALOG[s_selected_product_idx].name, 
                                              s_locked_weight_kg, 
                                              s_locked_total_price);
#endif

                            // Cập nhật màn hình OLED người bán
                            s_state = STATE_PAYMENT_QR;
                            update_oled_ui();

                            // Bíp 1 tiếng dài báo chốt đơn thành công
                            buzzer_beep(150, 1);
                            s_payment_start_time_us = esp_timer_get_time();
                        }

                    } else if (s_state == STATE_PAYMENT_QR) {
                        // Chong nhay kep khi nha nut: bo qua neu moi chot don duoi 1.5 giay
                        if (esp_timer_get_time() - s_payment_start_time_us < 1500000LL) {
                            break;
                        }
                        // Khách thanh toán xong, người bán ấn "OK" lần nữa để xác nhận thành công & đẩy lên Web
                        buzzer_beep(80, 2);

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
#if !TEST_OLED_ONLY
                        st7789_show_payment_success(s_locked_total_price);
#endif
                        vTaskDelay(pdMS_TO_TICKS(5000));

                        // Hiển thị lại màn hình chờ trên TFT & quay về cân lượt mới
#if !TEST_OLED_ONLY
                        st7789_show_welcome(MERCHANT_NAME);
#endif

                        s_state = STATE_IDLE_WEIGHING;
                        update_oled_ui();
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
                        buzzer_beep(80, 2);
                        update_oled_ui();
                    }
                    break;

                default:
                    break;
            }
        }

        // Tự động quay về màn hình chờ nếu treo thanh toán quá 120 giây
        if (s_state == STATE_PAYMENT_QR) {
            int64_t elapsed_us = esp_timer_get_time() - s_payment_start_time_us;
            if (elapsed_us > 120000000LL) { // 120 giây
                ESP_LOGI(TAG, "Het gio thanh toan (Timeout 60s), tro ve man hinh cho.");
#if !TEST_OLED_ONLY
                st7789_show_welcome(MERCHANT_NAME);
#endif
                s_state = STATE_IDLE_WEIGHING;
                update_oled_ui();
            }
        }
    }
}
