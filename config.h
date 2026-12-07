#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. CAU HINH PHAN CUNG GPIO - ESP32-C3 SUPERMINI
// ==========================================

// I2C Bus (Màn hình OLED 0.96 inch SSD1306 cho nguoi ban)
#define PIN_OLED_SDA        4
#define PIN_OLED_SCL        5

// SPI Bus (Màn hình màu TFT 2.8 inch ST7789 240x320 cho khach hang)
#define PIN_TFT_SCK         6
#define PIN_TFT_MOSI        7
#define PIN_TFT_CS          10
#define PIN_TFT_DC          3
#define PIN_TFT_RST         2

// Module ADC 24-bit Loadcell HX711
#define PIN_HX711_DT        0
#define PIN_HX711_SCK       1

// Rotary Encoder KY-040 (Núm xoay & Nút nhấn OK)
#define PIN_ENCODER_CLK     20
#define PIN_ENCODER_DT      21
#define PIN_ENCODER_SW      9   // Nút nhấn tích hợp trên núm xoay

// Còi báo Buzzer & LED trang thai
#define PIN_BUZZER          8   // Đồng thời là đèn LED xanh tích hợp trên ESP32-C3 SuperMini

// ==========================================
// 2. THONG TIN TAI KHOAN NGAN HANG NHAN TIEN (VIETQR)
// ==========================================
// MB Bank: 970422 | Vietcombank: 970436 | BIDV: 970418 | Techcombank: 970407
#define BANK_BIN            "970422"            // Ma BIN MB Bank
#if __has_include("local_config.h")
#include "local_config.h"
#endif

#ifndef BANK_ACCOUNT_NUM
#define BANK_ACCOUNT_NUM "0000000000"
#endif        // So tai khoan nguoi ban (Doi lai thanh STK nhom)
#define MERCHANT_NAME       "POSEIDON STORE"    // Ten cua hang / Nhom

// He so hieu chuan Loadcell (Tinh chinh khi can qua tai chuan)
#define LOADCELL_CALIBRATION_FACTOR   420.0f

// ==========================================
// 3. DANH MUC MAT HANG TRONG HE THONG BAN LE
// ==========================================
struct Product {
    const char* name;       // Ten mat hang
    unsigned long price;    // Don gia / 1 kg (VND)
};

const Product CATALOG[] = {
    {"Tao Envy My",     65000},
    {"Cam Sanh Tien Giang", 35000},
    {"Nho Den Khong Hat",  95000},
    {"Xoai Cat Hoa Loc",   50000},
    {"Thit Ba Chi Heo",   130000},
    {"Thit Bo Uc File",   240000},
    {"Ca Hoi Na Uy",      320000},
    {"Rau Muong Sach",     20000},
    {"Ca Chua Da Lat",     25000},
    {"Khoai Tay Vang",     30000}
};

const int TOTAL_PRODUCTS = sizeof(CATALOG) / sizeof(CATALOG[0]);

#endif
