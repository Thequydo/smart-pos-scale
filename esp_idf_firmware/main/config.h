#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "driver/gpio.h"

// ==========================================
// 0. CHE DO HIEN THI (FULL DUAL-SCREEN MODE)
// 1 = Chi dung 1 man hinh OLED 0.96"
// 0 = Chay day du 2 man hinh (OLED 0.96" + TFT 2.8" ST7789)
// ==========================================
#define TEST_OLED_ONLY          0
#define TFT_TEST_ONLY           0   // 1 = Test rieng man TFT (do/xanh la/xanh duong), 0 = Chay chuong trinh chinh
#define TFT_LANDSCAPE           1   // 1 = Man TFT dat nam ngang (320x240), 0 = Dat doc (240x320)

// ==========================================
// 1. CAU HINH PHAN CUNG GPIO - ESP32-C3-DEVKITM-1
// (Giu nguyen GPIO20/21 cho cong UART0 Monitor nap code & xem log)
// ==========================================

// I2C Bus cho màn hình LCD 1602 (Người bán)
#define PIN_OLED_SDA            GPIO_NUM_4
#define PIN_OLED_SCL            GPIO_NUM_5
#define I2C_MASTER_PORT         I2C_NUM_0
#define I2C_MASTER_FREQ_HZ      400000

// Soft-I2C cho màn hình OLED 0.96 inch SSD1306 (Khách hàng - dùng chung chân IO6/IO7 cũ của TFT)
#define PIN_OLED_2_SCL          GPIO_NUM_6
#define PIN_OLED_2_SDA          GPIO_NUM_7

// SPI Bus cho màn hình màu TFT 1.54 inch ST7789 (Khách hàng)
#define PIN_TFT_SCK             GPIO_NUM_6
#define PIN_TFT_MOSI            GPIO_NUM_7
#define PIN_TFT_CS              GPIO_NUM_10
#define PIN_TFT_DC              GPIO_NUM_3
#define PIN_TFT_RST             GPIO_NUM_8
#define TFT_SPI_HOST            SPI2_HOST

// Cảm biến cân nặng Loadcell + ADC 24bit HX711 (VCC noi 5V)
#define PIN_HX711_DT            GPIO_NUM_0
#define PIN_HX711_SCK           GPIO_NUM_1

// Rotary Encoder KY-040 (Núm xoay + Nút ấn OK)
#define PIN_ENCODER_CLK         GPIO_NUM_2
#define PIN_ENCODER_DT          GPIO_NUM_18
#define PIN_ENCODER_SW          GPIO_NUM_19

// Còi Buzzer (De GPIO_NUM_NC khi dang test UART0 Monitor; co the gan GPIO21 khi chay doc lap)
#define PIN_BUZZER              GPIO_NUM_NC

// ==========================================
// 2. THONG TIN TAI KHOAN NGAN HANG (VIETQR)
// ==========================================
#define BANK_BIN                "970415"            // VietinBank (Mã BIN VietQR)
#if __has_include("local_config.h")
#include "local_config.h"
#endif

#ifndef BANK_ACCOUNT_NUM
#define BANK_ACCOUNT_NUM "0000000000"
#endif        // Số tài khoản / Alias NGO QUANG THE
#define MERCHANT_NAME           "POSEIDON STORE"    // Tên cửa hàng
#define STORE_MOTTO             "CAN POS THONG MINH"

// Hệ số hiệu chuẩn Loadcell (420098.3 / 1000 = 420.0983 counts/gram)
#define LOADCELL_CALIBRATION_FACTOR   420.0983f

// ==========================================
// 3. DANH MUC HANG HOA BAN LE (CATALOG)
// ==========================================
typedef struct {
    const char *name;
    const char *web_name;
    uint32_t price_per_kg; // VND / kg
} product_item_t;

static const product_item_t CATALOG[] = {
    {"Tao Envy", "Táo Envy", 65000},
    {"Cam Sanh", "Cam sành", 35000},
    {"Nho Den My", "Nho đen Mỹ", 95000},
    {"Xoai Cat", "Xoài cát", 50000},
    {"Thit Ba Chi", "Thịt ba chỉ", 130000},
    {"Thit Bo Uc", "Thịt bò Úc", 240000},
    {"Ca Hoi Tuoi", "Cá hồi tươi", 320000},
    {"Rau Muong", "Rau muống", 20000},
    {"Ca Chua", "Cà chua", 25000},
    {"Khoai Tay", "Khoai tây", 30000}
};

#define TOTAL_PRODUCTS (sizeof(CATALOG) / sizeof(CATALOG[0]))

#endif // CONFIG_H
