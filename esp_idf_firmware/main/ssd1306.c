#include "ssd1306.h"
#include "qrcode.h"
#include <string.h>
#include "esp_log.h"
#include "rom/ets_sys.h"

static const char *TAG = "SSD1306";
static i2c_port_t s_i2c_port = I2C_NUM_0;
static gpio_num_t s_soft_sda = GPIO_NUM_NC;
static gpio_num_t s_soft_scl = GPIO_NUM_NC;
static bool s_use_soft_i2c = false;
static uint8_t s_buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

// Bảng font chữ ASCII cơ bản 5x8 (từ mã ASCII 32 ' ' đến 126 '~')
const uint8_t FONT5x8[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // 32 ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // 33 '!'
    {0x00, 0x07, 0x00, 0x07, 0x00}, // 34 '"'
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // 35 '#'
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // 36 '$'
    {0x23, 0x13, 0x08, 0x64, 0x62}, // 37 '%'
    {0x36, 0x49, 0x55, 0x22, 0x50}, // 38 '&'
    {0x00, 0x05, 0x03, 0x00, 0x00}, // 39 '\''
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // 40 '('
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // 41 ')'
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, // 42 '*'
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // 43 '+'
    {0x00, 0x50, 0x30, 0x00, 0x00}, // 44 ','
    {0x08, 0x08, 0x08, 0x08, 0x08}, // 45 '-'
    {0x00, 0x60, 0x60, 0x00, 0x00}, // 46 '.'
    {0x20, 0x10, 0x08, 0x04, 0x02}, // 47 '/'
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 48 '0'
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 49 '1'
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 50 '2'
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 51 '3'
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 52 '4'
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 53 '5'
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 54 '6'
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 55 '7'
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 56 '8'
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 57 '9'
    {0x00, 0x36, 0x36, 0x00, 0x00}, // 58 ':'
    {0x00, 0x56, 0x36, 0x00, 0x00}, // 59 ';'
    {0x00, 0x08, 0x14, 0x22, 0x41}, // 60 '<'
    {0x14, 0x14, 0x14, 0x14, 0x14}, // 61 '='
    {0x41, 0x22, 0x14, 0x08, 0x00}, // 62 '>'
    {0x02, 0x01, 0x51, 0x09, 0x06}, // 63 '?'
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // 64 '@'
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 65 'A'
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // 66 'B'
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // 67 'C'
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 68 'D'
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // 69 'E'
    {0x7F, 0x09, 0x09, 0x01, 0x01}, // 70 'F'
    {0x3E, 0x41, 0x41, 0x51, 0x32}, // 71 'G'
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 72 'H'
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // 73 'I'
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // 74 'J'
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // 75 'K'
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // 76 'L'
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, // 77 'M'
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 78 'N'
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 79 'O'
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // 80 'P'
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 81 'Q'
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // 82 'R'
    {0x46, 0x49, 0x49, 0x49, 0x31}, // 83 'S'
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // 84 'T'
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 85 'U'
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 86 'V'
    {0x7F, 0x20, 0x18, 0x20, 0x7F}, // 87 'W'
    {0x63, 0x14, 0x08, 0x14, 0x63}, // 88 'X'
    {0x03, 0x04, 0x78, 0x04, 0x03}, // 89 'Y'
    {0x61, 0x51, 0x49, 0x45, 0x43}, // 90 'Z'
    {0x00, 0x7F, 0x41, 0x41, 0x00}, // 91 '['
    {0x02, 0x04, 0x08, 0x10, 0x20}, // 92 '\'
    {0x00, 0x41, 0x41, 0x7F, 0x00}, // 93 ']'
    {0x04, 0x02, 0x01, 0x02, 0x04}, // 94 '^'
    {0x40, 0x40, 0x40, 0x40, 0x40}, // 95 '_'
    {0x00, 0x01, 0x02, 0x04, 0x00}, // 96 '`'
    {0x20, 0x54, 0x54, 0x54, 0x78}, // 97 'a'
    {0x7F, 0x48, 0x44, 0x44, 0x38}, // 98 'b'
    {0x38, 0x44, 0x44, 0x44, 0x20}, // 99 'c'
    {0x38, 0x44, 0x44, 0x48, 0x7F}, // 100 'd'
    {0x38, 0x54, 0x54, 0x54, 0x18}, // 101 'e'
    {0x08, 0x7E, 0x09, 0x01, 0x02}, // 102 'f'
    {0x08, 0x14, 0x54, 0x54, 0x3C}, // 103 'g'
    {0x7F, 0x08, 0x04, 0x04, 0x78}, // 104 'h'
    {0x00, 0x44, 0x7D, 0x40, 0x00}, // 105 'i'
    {0x20, 0x40, 0x44, 0x3D, 0x00}, // 106 'j'
    {0x7F, 0x10, 0x28, 0x44, 0x00}, // 107 'k'
    {0x00, 0x41, 0x7F, 0x40, 0x00}, // 108 'l'
    {0x7C, 0x04, 0x18, 0x04, 0x78}, // 109 'm'
    {0x7C, 0x08, 0x04, 0x04, 0x78}, // 110 'n'
    {0x38, 0x44, 0x44, 0x44, 0x38}, // 111 'o'
    {0x7C, 0x14, 0x14, 0x14, 0x08}, // 112 'p'
    {0x08, 0x14, 0x14, 0x18, 0x7C}, // 113 'q'
    {0x7C, 0x08, 0x04, 0x04, 0x08}, // 114 'r'
    {0x48, 0x54, 0x54, 0x54, 0x20}, // 115 's'
    {0x04, 0x3F, 0x44, 0x40, 0x20}, // 116 't'
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 117 'u'
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 118 'v'
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 119 'w'
    {0x44, 0x28, 0x10, 0x28, 0x44}, // 120 'x'
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 121 'y'
    {0x44, 0x64, 0x54, 0x4C, 0x44}, // 122 'z'
    {0x00, 0x08, 0x36, 0x41, 0x00}, // 123 '{'
    {0x00, 0x00, 0x7F, 0x00, 0x00}, // 124 '|'
    {0x00, 0x41, 0x36, 0x08, 0x00}, // 125 '}'
    {0x08, 0x08, 0x2A, 0x1C, 0x08}  // 126 '~'
};

static void soft_i2c_delay(void) {
    ets_delay_us(2);
}

static void soft_i2c_start(void) {
    gpio_set_level(s_soft_sda, 1);
    gpio_set_level(s_soft_scl, 1);
    soft_i2c_delay();
    gpio_set_level(s_soft_sda, 0);
    soft_i2c_delay();
    gpio_set_level(s_soft_scl, 0);
}

static void soft_i2c_stop(void) {
    gpio_set_level(s_soft_sda, 0);
    soft_i2c_delay();
    gpio_set_level(s_soft_scl, 1);
    soft_i2c_delay();
    gpio_set_level(s_soft_sda, 1);
    soft_i2c_delay();
}

static bool soft_i2c_write_byte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(s_soft_sda, (b >> i) & 1);
        soft_i2c_delay();
        gpio_set_level(s_soft_scl, 1);
        soft_i2c_delay();
        gpio_set_level(s_soft_scl, 0);
    }
    gpio_set_level(s_soft_sda, 1); // Release SDA for ACK
    soft_i2c_delay();
    gpio_set_level(s_soft_scl, 1);
    soft_i2c_delay();
    bool ack = (gpio_get_level(s_soft_sda) == 0);
    gpio_set_level(s_soft_scl, 0);
    return ack;
}

static esp_err_t i2c_write_bytes(const uint8_t *data, size_t len) {
    if (!s_use_soft_i2c) {
        return i2c_master_write_to_device(s_i2c_port, SSD1306_I2C_ADDR, data, len, pdMS_TO_TICKS(50));
    }
    soft_i2c_start();
    if (!soft_i2c_write_byte((SSD1306_I2C_ADDR << 1) | 0)) {
        soft_i2c_stop();
        return ESP_ERR_NOT_FOUND;
    }
    for (size_t i = 0; i < len; i++) {
        soft_i2c_write_byte(data[i]);
    }
    soft_i2c_stop();
    return ESP_OK;
}

static esp_err_t send_cmd(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd}; // Co = 0, D/C# = 0
    return i2c_write_bytes(data, sizeof(data));
}

esp_err_t ssd1306_init(i2c_port_t port, gpio_num_t sda, gpio_num_t scl) {
    s_i2c_port = port;
    s_soft_sda = sda;
    s_soft_scl = scl;
    // ESP32-C3 chi co 1 bo I2C_NUM_0 (dung cho LCD1602 o IO4/IO5), nen neu OLED dung chan khac thi chay Soft-I2C
    s_use_soft_i2c = (sda != GPIO_NUM_4 || scl != GPIO_NUM_5);

    if (s_use_soft_i2c) {
        gpio_config_t io_conf = {
            .intr_type = GPIO_INTR_DISABLE,
            .mode = GPIO_MODE_INPUT_OUTPUT_OD,
            .pin_bit_mask = (1ULL << sda) | (1ULL << scl),
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE
        };
        gpio_config(&io_conf);
        gpio_set_level(sda, 1);
        gpio_set_level(scl, 1);
    } else {
        i2c_config_t conf = {
            .mode = I2C_MODE_MASTER,
            .sda_io_num = sda,
            .sda_pullup_en = GPIO_PULLUP_ENABLE,
            .scl_io_num = scl,
            .scl_pullup_en = GPIO_PULLUP_ENABLE,
            .master.clk_speed = 400000
        };
        esp_err_t ret = i2c_param_config(port, &conf);
        if (ret != ESP_OK) return ret;
        ret = i2c_driver_install(port, conf.mode, 0, 0, 0);
        if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) return ret;
    }

    // Chuỗi lệnh khởi tạo SSD1306 128x64
    uint8_t init_cmds[] = {
        0xAE,       // Display OFF
        0xD5, 0x80, // Set display clock divide
        0xA8, 0x3F, // Set multiplex ratio 1/64
        0xD3, 0x00, // Set display offset 0
        0x40,       // Set start line 0
        0x8D, 0x14, // Charge Pump Enable
        0x20, 0x00, // Horizontal Addressing Mode
        0xA1,       // Segment Re-map (Col 127 mapped to SEG0)
        0xC8,       // COM Output Scan Direction Dec
        0xDA, 0x12, // COM Pins Hardware Config
        0x81, 0xCF, // Set Contrast
        0xD9, 0xF1, // Set Pre-charge Period
        0xDB, 0x40, // Set VCOMH Deselect Level
        0xA4,       // Entire Display ON Resume
        0xA6,       // Set Normal Display
        0xAF        // Display ON
    };

    // Kiem tra xem co OLED tai 0x3C khong
    if (send_cmd(0xAE) != ESP_OK) {
        ESP_LOGW(TAG, "Khong thay OLED SSD1306 tai 0x3C");
        return ESP_ERR_NOT_FOUND;
    }

    for (size_t i = 0; i < sizeof(init_cmds); i++) {
        send_cmd(init_cmds[i]);
    }

    ssd1306_clear();
    ssd1306_update();
    ESP_LOGI(TAG, "SSD1306 OLED khoi tao thanh cong!");
    return ESP_OK;
}

void ssd1306_clear(void) {
    memset(s_buffer, 0, sizeof(s_buffer));
}

void ssd1306_draw_pixel(int x, int y, bool on) {
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) return;
    int page = y / 8;
    int bit = y % 8;
    int index = page * SSD1306_WIDTH + x;
    if (on) {
        s_buffer[index] |= (1 << bit);
    } else {
        s_buffer[index] &= ~(1 << bit);
    }
}

void ssd1306_draw_hline(int x, int y, int w) {
    for (int i = 0; i < w; i++) {
        ssd1306_draw_pixel(x + i, y, true);
    }
}

void ssd1306_draw_string(int x, int y, const char *str, bool invert) {
    if (!str) return;
    int cur_x = x;
    while (*str) {
        char c = *str++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t *glyph = FONT5x8[c - 32];
        for (int col = 0; col < 5; col++) {
            uint8_t line = glyph[col];
            for (int row = 0; row < 8; row++) {
                bool pixel = (line & (1 << row)) != 0;
                ssd1306_draw_pixel(cur_x + col, y + row, invert ? !pixel : pixel);
            }
        }
        // Khoảng cách 1 pixel giữa các chữ
        for (int row = 0; row < 8; row++) {
            ssd1306_draw_pixel(cur_x + 5, y + row, invert);
        }
        cur_x += 6;
        if (cur_x >= SSD1306_WIDTH - 5) break;
    }
}

void ssd1306_draw_string_large(int x, int y, const char *str) {
    if (!str) return;
    int cur_x = x;
    while (*str) {
        char c = *str++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t *glyph = FONT5x8[c - 32];
        for (int col = 0; col < 5; col++) {
            uint8_t line = glyph[col];
            for (int row = 0; row < 8; row++) {
                bool pixel = (line & (1 << row)) != 0;
                // Phóng to 2x2 cho mỗi điểm ảnh
                ssd1306_draw_pixel(cur_x + col * 2,     y + row * 2,     pixel);
                ssd1306_draw_pixel(cur_x + col * 2 + 1, y + row * 2,     pixel);
                ssd1306_draw_pixel(cur_x + col * 2,     y + row * 2 + 1, pixel);
                ssd1306_draw_pixel(cur_x + col * 2 + 1, y + row * 2 + 1, pixel);
            }
        }
        cur_x += 12;
        if (cur_x >= SSD1306_WIDTH - 12) break;
    }
}

void ssd1306_draw_qr(const char *qr_data, int start_x, int start_y) {
    if (!qr_data) return;

    QRCode qrcode;
    static uint8_t buf[512];
    bool ok = false;
    for (uint8_t v = 5; v <= 10; v++) {
        if (qrcode_getBufferSize(v) <= sizeof(buf) &&
            qrcode_initText(&qrcode, buf, v, ECC_LOW, qr_data) == 0) {
            ok = true;
            break;
        }
    }
    if (!ok) return;

    if (start_x < 0) start_x = (SSD1306_WIDTH - qrcode.size) / 2;
    if (start_y < 0) start_y = (SSD1306_HEIGHT - qrcode.size) / 2;

    // Ve nen trang (pixel ON) lam vung dem (quiet zone 2px) bao quanh ma QR
    int pad = 2;
    for (int y = -pad; y < qrcode.size + pad; y++) {
        for (int x = -pad; x < qrcode.size + pad; x++) {
            bool is_dark = false;
            if (x >= 0 && x < qrcode.size && y >= 0 && y < qrcode.size) {
                is_dark = qrcode_getModule(&qrcode, (uint8_t)x, (uint8_t)y);
            }
            // Tren OLED don sac, nen sang (true) va diem QR toi (false) de camera de quet hon
            ssd1306_draw_pixel(start_x + x, start_y + y, !is_dark);
        }
    }
}

esp_err_t ssd1306_update(void) {
    // Đặt lại con trỏ cột và hàng
    send_cmd(0x21); // Set Column Address
    send_cmd(0x00);
    send_cmd(SSD1306_WIDTH - 1);

    send_cmd(0x22); // Set Page Address
    send_cmd(0x00);
    send_cmd(0x07);

    // Gửi dữ liệu theo từng gói I2C 64 bytes
    uint8_t packet[65];
    packet[0] = 0x40; // Co = 0, D/C# = 1 (Dữ liệu hiển thị)

    for (int i = 0; i < sizeof(s_buffer); i += 64) {
        memcpy(packet + 1, s_buffer + i, 64);
        i2c_write_bytes(packet, 65);
    }
    return ESP_OK;
}
