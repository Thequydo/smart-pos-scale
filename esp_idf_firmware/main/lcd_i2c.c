#include "lcd_i2c.h"
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_rom_sys.h"

static const char *TAG = "LCD_I2C";

#define LCD_RS_BIT  0x01
#define LCD_EN_BIT  0x04
#define LCD_BL_BIT  0x08

static i2c_port_t s_port = I2C_NUM_0;
static uint8_t s_addr = 0x27;
static uint8_t s_bl = LCD_BL_BIT;
static bool s_ok = false;

static esp_err_t write_raw(uint8_t data) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (s_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, data, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(s_port, cmd, pdMS_TO_TICKS(50));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static void pulse_en(uint8_t data) {
    write_raw(data | LCD_EN_BIT);
    esp_rom_delay_us(1);
    write_raw(data & ~LCD_EN_BIT);
    esp_rom_delay_us(50);
}

static void write4(uint8_t nibble, bool is_data) {
    uint8_t data = (nibble & 0xF0) | s_bl;
    if (is_data) data |= LCD_RS_BIT;
    pulse_en(data);
}

static void write_byte(uint8_t val, bool is_data) {
    if (!s_ok) return;
    write4(val & 0xF0, is_data);
    write4((val << 4) & 0xF0, is_data);
}

static void send_cmd(uint8_t cmd) {
    write_byte(cmd, false);
    if (cmd == 0x01 || cmd == 0x02) {
        esp_rom_delay_us(2000);
    }
}

esp_err_t lcd_i2c_init(i2c_port_t port, gpio_num_t sda, gpio_num_t scl) {
    s_port = port;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000,
    };
    esp_err_t ret = i2c_param_config(port, &conf);
    if (ret != ESP_OK) return ret;
    ret = i2c_driver_install(port, conf.mode, 0, 0, 0);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) return ret;

    vTaskDelay(pdMS_TO_TICKS(50));

    // Tu dong do dia chi 0x27 hoac 0x3F
    const uint8_t addrs[] = { 0x27, 0x3F };
    bool found = false;
    for (int i = 0; i < 2; i++) {
        s_addr = addrs[i];
        if (write_raw(s_bl) == ESP_OK) {
            found = true;
            break;
        }
    }
    if (!found) {
        ESP_LOGW(TAG, "Khong tim thay LCD I2C (0x27/0x3F)");
        return ESP_ERR_NOT_FOUND;
    }

    s_ok = true;
    write4(0x30, false);
    esp_rom_delay_us(4500);
    write4(0x30, false);
    esp_rom_delay_us(4500);
    write4(0x30, false);
    esp_rom_delay_us(150);
    write4(0x20, false);

    send_cmd(0x28); // 4-bit, 2+ dong, font 5x8
    send_cmd(0x0C); // Bat hien thi, tat con tro
    send_cmd(0x06); // Tu tang con tro
    lcd_i2c_clear();

    ESP_LOGI(TAG, "LCD I2C khoi tao thanh cong tai dia chi 0x%02X!", s_addr);
    return ESP_OK;
}

void lcd_i2c_clear(void) {
    send_cmd(0x01);
}

void lcd_i2c_set_cursor(uint8_t row, uint8_t col) {
    static const uint8_t row_offset[] = { 0x00, 0x40, 0x14, 0x54 };
    if (row > 3) row = 3;
    if (col > 19) col = 19;
    send_cmd(0x80 | (row_offset[row] + col));
}

void lcd_i2c_print(const char *str) {
    if (!s_ok || !str) return;
    while (*str) {
        write_byte((uint8_t)(*str), true);
        str++;
    }
}

void lcd_i2c_line(uint8_t row, const char *text) {
    if (!s_ok) return;
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16.16s", text ? text : "");
    lcd_i2c_set_cursor(row, 0);
    lcd_i2c_print(buf);
}
