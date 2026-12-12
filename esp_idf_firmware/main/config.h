#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "driver/gpio.h"

#define TFT_TEST_ONLY           0
#define TFT_LANDSCAPE           1

#define PIN_LCD_SDA            GPIO_NUM_7
#define PIN_LCD_SCL            GPIO_NUM_8
#define I2C_MASTER_PORT         I2C_NUM_0
#define I2C_MASTER_FREQ_HZ      400000

#define PIN_TFT_SCK             GPIO_NUM_2
#define PIN_TFT_MOSI            GPIO_NUM_3
#define PIN_TFT_CS              GPIO_NUM_10
#define PIN_TFT_DC              GPIO_NUM_1
#define PIN_TFT_RST             GPIO_NUM_0
#define TFT_SPI_HOST            SPI2_HOST

#define PIN_HX711_DT            GPIO_NUM_5
#define PIN_HX711_SCK           GPIO_NUM_6

#define PIN_ENCODER_CLK         GPIO_NUM_4
#define PIN_ENCODER_DT          GPIO_NUM_18
#define PIN_ENCODER_SW          GPIO_NUM_19

#if __has_include("local_config.h")
#include "local_config.h"
#endif

#define BANK_BIN                "970415"
#ifndef BANK_ACCOUNT_NUM
#define BANK_ACCOUNT_NUM        "YOUR_BANK_ACCOUNT_NUMBER"
#endif
#define MERCHANT_NAME           "POSEIDON STORE"
#define STORE_MOTTO             "CAN POS THONG MINH"

#define LOADCELL_CALIBRATION_FACTOR   420.0983f

typedef struct {
    const char *name;
    const char *web_name;
    uint32_t price_per_kg;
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

#endif
