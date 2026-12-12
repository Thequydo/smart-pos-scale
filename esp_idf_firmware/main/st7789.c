#include "st7789.h"
#include "qr_image.h"
#include "vn_font.h"
#include "product_images.h"
#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ST7789";
static spi_device_handle_t s_spi = NULL;
static gpio_num_t s_sck_pin = GPIO_NUM_NC;
static gpio_num_t s_mosi_pin = GPIO_NUM_NC;
static gpio_num_t s_cs_pin = GPIO_NUM_NC;
static gpio_num_t s_dc_pin = GPIO_NUM_NC;
static gpio_num_t s_rst_pin = GPIO_NUM_NC;

#define TFT_USE_SOFT_SPI 0

static int s_soft_spi_mode = 0;

static const uint8_t FONT5x8[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x5F, 0x00, 0x00},
    {0x00, 0x07, 0x00, 0x07, 0x00},
    {0x14, 0x7F, 0x14, 0x7F, 0x14},
    {0x24, 0x2A, 0x7F, 0x2A, 0x12},
    {0x23, 0x13, 0x08, 0x64, 0x62},
    {0x36, 0x49, 0x55, 0x22, 0x50},
    {0x00, 0x05, 0x03, 0x00, 0x00},
    {0x00, 0x1C, 0x22, 0x41, 0x00},
    {0x00, 0x41, 0x22, 0x1C, 0x00},
    {0x08, 0x2A, 0x1C, 0x2A, 0x08},
    {0x08, 0x08, 0x3E, 0x08, 0x08},
    {0x00, 0x50, 0x30, 0x00, 0x00},
    {0x08, 0x08, 0x08, 0x08, 0x08},
    {0x00, 0x60, 0x60, 0x00, 0x00},
    {0x20, 0x10, 0x08, 0x04, 0x02},
    {0x3E, 0x51, 0x49, 0x45, 0x3E},
    {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46},
    {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30},
    {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36},
    {0x06, 0x49, 0x49, 0x29, 0x1E},
    {0x00, 0x36, 0x36, 0x00, 0x00},
    {0x00, 0x56, 0x36, 0x00, 0x00},
    {0x00, 0x08, 0x14, 0x22, 0x41},
    {0x14, 0x14, 0x14, 0x14, 0x14},
    {0x41, 0x22, 0x14, 0x08, 0x00},
    {0x02, 0x01, 0x51, 0x09, 0x06},
    {0x32, 0x49, 0x79, 0x41, 0x3E},
    {0x7E, 0x11, 0x11, 0x11, 0x7E},
    {0x7F, 0x49, 0x49, 0x49, 0x36},
    {0x3E, 0x41, 0x41, 0x41, 0x22},
    {0x7F, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x49, 0x49, 0x49, 0x41},
    {0x7F, 0x09, 0x09, 0x01, 0x01},
    {0x3E, 0x41, 0x41, 0x51, 0x32},
    {0x7F, 0x08, 0x08, 0x08, 0x7F},
    {0x00, 0x41, 0x7F, 0x41, 0x00},
    {0x20, 0x40, 0x41, 0x3F, 0x01},
    {0x7F, 0x08, 0x14, 0x22, 0x41},
    {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x04, 0x02, 0x7F},
    {0x7F, 0x04, 0x08, 0x10, 0x7F},
    {0x3E, 0x41, 0x41, 0x41, 0x3E},
    {0x7F, 0x09, 0x09, 0x09, 0x06},
    {0x3E, 0x41, 0x51, 0x21, 0x5E},
    {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x46, 0x49, 0x49, 0x49, 0x31},
    {0x01, 0x01, 0x7F, 0x01, 0x01},
    {0x3F, 0x40, 0x40, 0x40, 0x3F},
    {0x1F, 0x20, 0x40, 0x20, 0x1F},
    {0x7F, 0x20, 0x18, 0x20, 0x7F},
    {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x03, 0x04, 0x78, 0x04, 0x03},
    {0x61, 0x51, 0x49, 0x45, 0x43},
    {0x00, 0x7F, 0x41, 0x41, 0x00},
    {0x02, 0x04, 0x08, 0x10, 0x20},
    {0x00, 0x41, 0x41, 0x7F, 0x00},
    {0x04, 0x02, 0x01, 0x02, 0x04},
    {0x40, 0x40, 0x40, 0x40, 0x40},
    {0x00, 0x01, 0x02, 0x04, 0x00},
    {0x20, 0x54, 0x54, 0x54, 0x78},
    {0x7F, 0x48, 0x44, 0x44, 0x38},
    {0x38, 0x44, 0x44, 0x44, 0x20},
    {0x38, 0x44, 0x44, 0x48, 0x7F},
    {0x38, 0x54, 0x54, 0x54, 0x18},
    {0x08, 0x7E, 0x09, 0x01, 0x02},
    {0x08, 0x14, 0x54, 0x54, 0x3C},
    {0x7F, 0x08, 0x04, 0x04, 0x78},
    {0x00, 0x44, 0x7D, 0x40, 0x00},
    {0x20, 0x40, 0x44, 0x3D, 0x00},
    {0x7F, 0x10, 0x28, 0x44, 0x00},
    {0x00, 0x41, 0x7F, 0x40, 0x00},
    {0x7C, 0x04, 0x18, 0x04, 0x78},
    {0x7C, 0x08, 0x04, 0x04, 0x78},
    {0x38, 0x44, 0x44, 0x44, 0x38},
    {0x7C, 0x14, 0x14, 0x14, 0x08},
    {0x08, 0x14, 0x14, 0x18, 0x7C},
    {0x7C, 0x08, 0x04, 0x04, 0x08},
    {0x48, 0x54, 0x54, 0x54, 0x20},
    {0x04, 0x3F, 0x44, 0x40, 0x20},
    {0x3C, 0x40, 0x40, 0x20, 0x7C},
    {0x1C, 0x20, 0x40, 0x20, 0x1C},
    {0x3C, 0x40, 0x30, 0x40, 0x3C},
    {0x44, 0x28, 0x10, 0x28, 0x44},
    {0x0C, 0x50, 0x50, 0x50, 0x3C},
    {0x44, 0x64, 0x54, 0x4C, 0x44},
    {0x00, 0x08, 0x36, 0x41, 0x00},
    {0x00, 0x00, 0x7F, 0x00, 0x00},
    {0x00, 0x41, 0x36, 0x08, 0x00},
    {0x08, 0x08, 0x2A, 0x1C, 0x08}
};

static inline void soft_spi_write_byte(uint8_t b) {
    if (s_soft_spi_mode == 3) {
        for (int i = 7; i >= 0; i--) {
            gpio_set_level(s_sck_pin, 0);
            gpio_set_level(s_mosi_pin, (b >> i) & 1);
            gpio_set_level(s_sck_pin, 1);
        }
    } else {
        for (int i = 7; i >= 0; i--) {
            gpio_set_level(s_mosi_pin, (b >> i) & 1);
            gpio_set_level(s_sck_pin, 1);
            gpio_set_level(s_sck_pin, 0);
        }
    }
}

static void send_cmd(uint8_t cmd) {
    gpio_set_level(s_dc_pin, 0);
#if TFT_USE_SOFT_SPI
    gpio_set_level(s_cs_pin, 0);
    soft_spi_write_byte(cmd);
    gpio_set_level(s_cs_pin, 1);
#else
    spi_transaction_t t = {
        .length = 8,
        .flags = SPI_TRANS_USE_TXDATA,
        .tx_data = { cmd }
    };
    spi_device_polling_transmit(s_spi, &t);
#endif
}

static void send_data(const uint8_t *data, size_t len) {
    if (len == 0) return;
    gpio_set_level(s_dc_pin, 1);
#if TFT_USE_SOFT_SPI
    gpio_set_level(s_cs_pin, 0);
    for (size_t i = 0; i < len; i++) {
        soft_spi_write_byte(data[i]);
    }
    gpio_set_level(s_cs_pin, 1);
#else
    spi_transaction_t t = { 0 };
    t.length = len * 8;
    if (len <= 4) {
        t.flags = SPI_TRANS_USE_TXDATA;
        memcpy(t.tx_data, data, len);
    } else {
        t.tx_buffer = data;
    }
    spi_device_polling_transmit(s_spi, &t);
#endif
}

static void send_data_byte(uint8_t b) {
    send_data(&b, 1);
}

static void set_window(int x0, int y0, int x1, int y1) {
    send_cmd(0x2A);
    uint8_t data_x[] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    send_data(data_x, 4);

    send_cmd(0x2B);
    uint8_t data_y[] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
    send_data(data_y, 4);

    send_cmd(0x2C);
}

esp_err_t st7789_init(spi_host_device_t host, gpio_num_t sck, gpio_num_t mosi,
                      gpio_num_t cs, gpio_num_t dc, gpio_num_t rst) {
    s_sck_pin = sck;
    s_mosi_pin = mosi;
    s_cs_pin = cs;
    s_dc_pin = dc;
    s_rst_pin = rst;

    gpio_reset_pin(dc);
    if (rst != GPIO_NUM_NC) gpio_reset_pin(rst);
#if TFT_USE_SOFT_SPI
    gpio_reset_pin(sck);
    gpio_reset_pin(mosi);
    gpio_reset_pin(cs);
#endif

    uint64_t pin_mask = (1ULL << dc);
    if (rst != GPIO_NUM_NC) {
        pin_mask |= (1ULL << rst);
    }
#if TFT_USE_SOFT_SPI
    pin_mask |= (1ULL << sck) | (1ULL << mosi) | (1ULL << cs);
#endif
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = pin_mask,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };
    gpio_config(&io_conf);

#if TFT_USE_SOFT_SPI
    gpio_set_level(s_sck_pin, 0);
    gpio_set_level(s_mosi_pin, 0);
    gpio_set_level(s_cs_pin, 1);
    gpio_set_level(s_dc_pin, 1);
#else

    spi_bus_config_t buscfg = {
        .miso_io_num = -1,
        .mosi_io_num = mosi,
        .sclk_io_num = sck,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = ST7789_WIDTH * 32 * sizeof(uint16_t)
    };
    esp_err_t ret = spi_bus_initialize(host, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) return ret;

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 4 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = cs,
        .queue_size = 7
    };
    ret = spi_bus_add_device(host, &devcfg, &s_spi);
    if (ret != ESP_OK) return ret;
#endif

    if (rst != GPIO_NUM_NC) {
        gpio_set_level(rst, 1);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(rst, 0);
        vTaskDelay(pdMS_TO_TICKS(50));
        gpio_set_level(rst, 1);
        vTaskDelay(pdMS_TO_TICKS(150));
    }

    send_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(150));

    send_cmd(0x11);
    vTaskDelay(pdMS_TO_TICKS(120));

    send_cmd(0x36);
    send_data_byte(0x00);

    send_cmd(0x3A);
    send_data_byte(0x55);

    send_cmd(0xB2);
    const uint8_t b2_data[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
    send_data(b2_data, sizeof(b2_data));

    send_cmd(0xB7);
    send_data_byte(0x35);

    send_cmd(0xBB);
    send_data_byte(0x19);

    send_cmd(0xC0);
    send_data_byte(0x2C);

    send_cmd(0xC2);
    send_data_byte(0x01);

    send_cmd(0xC3);
    send_data_byte(0x12);

    send_cmd(0xC4);
    send_data_byte(0x20);

    send_cmd(0xC6);
    send_data_byte(0x0F);

    send_cmd(0xD0);
    const uint8_t d0_data[] = {0xA4, 0xA1};
    send_data(d0_data, sizeof(d0_data));

    send_cmd(0xE0);
    const uint8_t e0_data[] = {0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23};
    send_data(e0_data, sizeof(e0_data));

    send_cmd(0xE1);
    const uint8_t e1_data[] = {0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23};
    send_data(e1_data, sizeof(e1_data));

    send_cmd(0x21);

    send_cmd(0x13);
    vTaskDelay(pdMS_TO_TICKS(10));

    send_cmd(0x29);
    vTaskDelay(pdMS_TO_TICKS(50));

    st7789_fill_screen(COLOR_RED);
    vTaskDelay(pdMS_TO_TICKS(300));

#if TFT_USE_SOFT_SPI
    s_soft_spi_mode = 3;
    gpio_set_level(s_sck_pin, 1);
    send_cmd(0x11);
    vTaskDelay(pdMS_TO_TICKS(120));
    send_cmd(0x29);
    vTaskDelay(pdMS_TO_TICKS(50));
    st7789_fill_screen(COLOR_GREEN);
    vTaskDelay(pdMS_TO_TICKS(300));
    s_soft_spi_mode = 0;
    gpio_set_level(s_sck_pin, 0);
#endif
    st7789_fill_screen(COLOR_BLACK);
    ESP_LOGI(TAG, "ST7789 1.54 inch TFT (240x240) khoi tao thanh cong!");
    return ESP_OK;
}

void st7789_fill_rect(int x, int y, int w, int h, uint16_t color) {
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || w <= 0 || h <= 0) return;
    if (x + w > ST7789_WIDTH) w = ST7789_WIDTH - x;
    if (y + h > ST7789_HEIGHT) h = ST7789_HEIGHT - y;

    set_window(x, y, x + w - 1, y + h - 1);

    uint8_t color_bytes[2] = { (uint8_t)(color >> 8), (uint8_t)(color & 0xFF) };

    static DMA_ATTR uint8_t line_buf[240 * 2];
    for (int i = 0; i < w; i++) {
        line_buf[i * 2] = color_bytes[0];
        line_buf[i * 2 + 1] = color_bytes[1];
    }

    gpio_set_level(s_dc_pin, 1);
#if TFT_USE_SOFT_SPI
    gpio_set_level(s_cs_pin, 0);
    for (int row = 0; row < h; row++) {
        for (int i = 0; i < w; i++) {
            soft_spi_write_byte(color_bytes[0]);
            soft_spi_write_byte(color_bytes[1]);
        }
    }
    gpio_set_level(s_cs_pin, 1);
#else
    for (int row = 0; row < h; row++) {
        spi_transaction_t t = {
            .length = w * 16,
            .tx_buffer = line_buf
        };
        spi_device_polling_transmit(s_spi, &t);
    }
#endif
}

void st7789_fill_screen(uint16_t color) {
    st7789_fill_rect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}

void st7789_draw_string(int x, int y, const char *str, uint16_t fg, uint16_t bg, int scale) {
    if (!str || scale <= 0) return;
    int cur_x = x;
    while (*str) {
        char c = *str++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t *glyph = FONT5x8[c - 32];
        for (int col = 0; col < 5; col++) {
            uint8_t line = glyph[col];
            for (int row = 0; row < 8; row++) {
                uint16_t color = (line & (1 << row)) ? fg : bg;
                if (color != bg || bg != fg) {
                    st7789_fill_rect(cur_x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }

        st7789_fill_rect(cur_x + 5 * scale, y, scale, 8 * scale, bg);
        cur_x += 6 * scale;
        if (cur_x >= ST7789_WIDTH - 6 * scale) break;
    }
}

void st7789_draw_qr(QRCode *qrcode, int start_x, int start_y, int scale) {
    if (!qrcode || scale <= 0) return;
    for (uint8_t y = 0; y < qrcode->size; y++) {
        for (uint8_t x = 0; x < qrcode->size; x++) {
            uint16_t color = qrcode_getModule(qrcode, x, y) ? COLOR_BLACK : COLOR_WHITE;
            st7789_fill_rect(start_x + x * scale, start_y + y * scale, scale, scale, color);
        }
    }
}

static uint16_t utf8_next(const char **p) {
    const uint8_t *s = (const uint8_t *)(*p);
    if (!s || !*s) return 0;
    uint16_t cp = 0;
    if (s[0] < 0x80) {
        cp = s[0];
        *p += 1;
    } else if ((s[0] & 0xE0) == 0xC0 && s[1]) {
        cp = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F);
        *p += 2;
    } else if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
        cp = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        *p += 3;
    } else {
        *p += 1;
        cp = '?';
    }
    return cp;
}

static const vn_glyph_t *find_vn_glyph(uint16_t cp) {
    int lo = 0, hi = VN_FONT_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (VN_FONT_GLYPHS[mid].codepoint == cp) return &VN_FONT_GLYPHS[mid];
        if (VN_FONT_GLYPHS[mid].codepoint < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return NULL;
}

static int measure_utf8(const char *str) {
    int total = 0;
    const char *p = str;
    uint16_t cp;
    while ((cp = utf8_next(&p)) != 0) {
        const vn_glyph_t *g = find_vn_glyph(cp);
        total += g ? g->advance : 6;
    }
    return total;
}

static void draw_utf8(int x, int y, const char *str, uint16_t fg, uint16_t bg) {
    if (!str) return;
    int cur_x = x;
    const char *p = str;
    uint16_t cp;
    static DMA_ATTR uint8_t char_buf[24 * VN_FONT_HEIGHT * 2];
    uint8_t fg_hi = (uint8_t)(fg >> 8), fg_lo = (uint8_t)(fg & 0xFF);
    uint8_t bg_hi = (uint8_t)(bg >> 8), bg_lo = (uint8_t)(bg & 0xFF);

    while ((cp = utf8_next(&p)) != 0) {
        const vn_glyph_t *g = find_vn_glyph(cp);
        if (!g) {
            cur_x += 6;
            continue;
        }
        if (cur_x + g->width > ST7789_WIDTH) break;

        if (g->width > 0 && cp != ' ') {
            const uint8_t *bmp = &VN_FONT_BITMAP[g->offset];
            int idx = 0;
            for (int row = 0; row < VN_FONT_HEIGHT; row++) {
                for (int col = 0; col < g->width; col++) {
                    bool on = (bmp[row * g->bpr + (col >> 3)] & (1 << (7 - (col & 7)))) != 0;
                    char_buf[idx++] = on ? fg_hi : bg_hi;
                    char_buf[idx++] = on ? fg_lo : bg_lo;
                }
            }
            set_window(cur_x, y, cur_x + g->width - 1, y + VN_FONT_HEIGHT - 1);
            gpio_set_level(s_dc_pin, 1);
#if TFT_USE_SOFT_SPI
            gpio_set_level(s_cs_pin, 0);
            for (int i = 0; i < idx; i++) soft_spi_write_byte(char_buf[i]);
            gpio_set_level(s_cs_pin, 1);
#else
            spi_transaction_t t = { .length = idx * 8, .tx_buffer = char_buf };
            spi_device_polling_transmit(s_spi, &t);
#endif
        }
        cur_x += g->advance;
    }
}

static void draw_rgb565_box(int x, int y, int w, int h, const uint16_t *img_data) {
    if (!img_data || w <= 0 || h <= 0) return;
    set_window(x, y, x + w - 1, y + h - 1);
    static DMA_ATTR uint8_t line_buf[ST7789_WIDTH * 2];
    gpio_set_level(s_dc_pin, 1);
#if TFT_USE_SOFT_SPI
    gpio_set_level(s_cs_pin, 0);
    for (int row = 0; row < h; row++) {
        const uint8_t *rb = (const uint8_t *)&img_data[row * w];
        for (int i = 0; i < w * 2; i++) soft_spi_write_byte(rb[i]);
    }
    gpio_set_level(s_cs_pin, 1);
#else
    for (int row = 0; row < h; row++) {
        memcpy(line_buf, &img_data[row * w], w * 2);
        spi_transaction_t t = { .length = w * 16, .tx_buffer = line_buf };
        spi_device_polling_transmit(s_spi, &t);
    }
#endif
}

static void draw_filled_circle(int cx, int cy, int r, uint16_t color) {
    for (int dy = -r; dy <= r; dy++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
        st7789_fill_rect(cx - dx, cy + dy, 2 * dx + 1, 1, color);
    }
}

void st7789_show_product(int index, int total, const char *product_name, uint32_t price_per_kg) {
    const uint16_t BG_LIGHT   = 0xF7BE;
    const uint16_t BORDER     = 0xCE79;
    const uint16_t ORANGE     = 0xFD20;
    const uint16_t PURPLE     = 0x780F;
    const uint16_t BROWN      = 0xA280;
    const uint16_t SALMON     = 0xFC70;
    const uint16_t DARK_RED   = 0xB800;
    const uint16_t LEAF_GREEN = 0x2544;
    const uint16_t POTATO_COL = 0xC4A4;

    st7789_fill_screen(BG_LIGHT);

    st7789_fill_rect(0, 0, ST7789_WIDTH, 34, COLOR_DARKBLUE);
    char hdr[40];
    snprintf(hdr, sizeof(hdr), "CHỌN MÓN (%02d/%02d)", (index + 1) % 100, total % 100);
    int hdr_x = (ST7789_WIDTH - measure_utf8(hdr)) / 2;
    if (hdr_x < 4) hdr_x = 4;
    draw_utf8(hdr_x, 7, hdr, COLOR_WHITE, COLOR_DARKBLUE);

    st7789_fill_rect(54, 38, 132, 114, BORDER);
    if (index >= 0 && index < 10 && PRODUCT_IMAGES[index] != NULL) {
        draw_rgb565_box(56, 40, PROD_IMG_W, PROD_IMG_H, PRODUCT_IMAGES[index]);
    } else {
        st7789_fill_rect(56, 40, 128, 110, COLOR_WHITE);

        int cx = 120, cy = 98;
        switch (index % 10) {
        case 0:
            draw_filled_circle(cx - 10, cy + 4, 22, COLOR_RED);
            draw_filled_circle(cx + 10, cy + 4, 22, COLOR_RED);
            st7789_fill_rect(cx - 2, cy - 28, 4, 14, BROWN);
            st7789_fill_rect(cx + 2, cy - 26, 14, 7, LEAF_GREEN);
            st7789_fill_rect(cx - 18, cy - 6, 6, 8, COLOR_WHITE);
            break;
        case 1:
            draw_filled_circle(cx, cy + 2, 28, ORANGE);
            st7789_fill_rect(cx - 2, cy - 32, 4, 10, BROWN);
            st7789_fill_rect(cx + 2, cy - 32, 14, 7, LEAF_GREEN);
            st7789_fill_rect(cx - 14, cy - 12, 6, 6, COLOR_YELLOW);
            break;
        case 2:
            st7789_fill_rect(cx - 2, cy - 34, 4, 12, BROWN);
            st7789_fill_rect(cx + 2, cy - 32, 12, 6, LEAF_GREEN);
            draw_filled_circle(cx - 18, cy - 12, 9, PURPLE);
            draw_filled_circle(cx,      cy - 12, 9, PURPLE);
            draw_filled_circle(cx + 18, cy - 12, 9, PURPLE);
            draw_filled_circle(cx - 9,  cy + 4,  9, PURPLE);
            draw_filled_circle(cx + 9,  cy + 4,  9, PURPLE);
            draw_filled_circle(cx,      cy + 20, 9, PURPLE);
            break;
        case 3:
            draw_filled_circle(cx - 6, cy + 6, 22, COLOR_YELLOW);
            draw_filled_circle(cx + 10, cy - 4, 20, COLOR_YELLOW);
            st7789_fill_rect(cx + 12, cy - 28, 12, 6, LEAF_GREEN);
            break;
        case 4:
            st7789_fill_rect(cx - 34, cy - 20, 68, 42, COLOR_RED);
            st7789_fill_rect(cx - 34, cy - 6,  68, 7,  COLOR_WHITE);
            st7789_fill_rect(cx - 34, cy + 8,  68, 6,  COLOR_WHITE);
            break;
        case 5:
            draw_filled_circle(cx - 10, cy, 24, DARK_RED);
            draw_filled_circle(cx + 14, cy + 2, 20, DARK_RED);
            st7789_fill_rect(cx - 16, cy - 8, 28, 4, COLOR_WHITE);
            st7789_fill_rect(cx - 4, cy + 6, 22, 4, COLOR_WHITE);
            break;
        case 6:
            draw_filled_circle(cx, cy, 26, SALMON);
            st7789_fill_rect(cx - 18, cy - 10, 4, 20, COLOR_WHITE);
            st7789_fill_rect(cx - 4,  cy - 12, 4, 24, COLOR_WHITE);
            st7789_fill_rect(cx + 10, cy - 10, 4, 20, COLOR_WHITE);
            draw_filled_circle(cx - 26, cy, 6, COLOR_WHITE);
            break;
        case 7:
            for (int i = -18; i <= 18; i += 9) {
                st7789_fill_rect(cx + i - 2, cy - 10, 4, 38, LEAF_GREEN);
                draw_filled_circle(cx + i, cy - 16, 8, COLOR_GREEN);
            }
            st7789_fill_rect(cx - 20, cy + 12, 40, 5, ORANGE);
            break;
        case 8:
            draw_filled_circle(cx, cy + 4, 26, COLOR_RED);
            st7789_fill_rect(cx - 14, cy - 24, 28, 6, LEAF_GREEN);
            st7789_fill_rect(cx - 2,  cy - 30, 4, 10, LEAF_GREEN);
            st7789_fill_rect(cx - 14, cy - 8, 6, 6, COLOR_WHITE);
            break;
        default:
            draw_filled_circle(cx - 12, cy + 2, 20, POTATO_COL);
            draw_filled_circle(cx + 12, cy - 2, 20, POTATO_COL);
            st7789_fill_rect(cx - 10, cy - 6, 4, 4, BROWN);
            st7789_fill_rect(cx + 8,  cy + 6, 4, 4, BROWN);
            break;
        }
    }

    static const char *const VN_PRODUCT_NAMES[10] = {
        "Táo Envy", "Cam Sành", "Nho Đen Mỹ", "Xoài Cát", "Thịt Ba Chỉ",
        "Thịt Bò Úc", "Cá Hồi Tươi", "Rau Muống", "Cà Chua", "Khoai Tây"
    };

    const char *nm = (index >= 0 && index < 10) ? VN_PRODUCT_NAMES[index] : (product_name ? product_name : "San pham");
    int nm_x = (ST7789_WIDTH - measure_utf8(nm)) / 2;
    if (nm_x < 4) nm_x = 4;
    draw_utf8(nm_x, 162, nm, COLOR_BLACK, BG_LIGHT);

    st7789_fill_rect(0, 198, ST7789_WIDTH, 42, COLOR_DARKBLUE);
    char pr[32];
    snprintf(pr, sizeof(pr), "%lu.%03lu đ/kg",
             (unsigned long)(price_per_kg / 1000), (unsigned long)(price_per_kg % 1000));
    int pr_x = (ST7789_WIDTH - measure_utf8(pr)) / 2;
    if (pr_x < 4) pr_x = 4;
    draw_utf8(pr_x, 209, pr, COLOR_YELLOW, COLOR_DARKBLUE);
}

void st7789_show_welcome(const char *store_name) {
    (void)store_name;
    st7789_draw_rgb565_image(qr_image);
}

void st7789_draw_rgb565_image(const uint16_t *img_data) {
    if (!img_data) return;
    set_window(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1);

    static DMA_ATTR uint8_t line_buf[ST7789_WIDTH * 2];
    gpio_set_level(s_dc_pin, 1);

#if TFT_USE_SOFT_SPI
    gpio_set_level(s_cs_pin, 0);
    for (int row = 0; row < ST7789_HEIGHT; row++) {
        const uint8_t *row_bytes = (const uint8_t *)&img_data[row * ST7789_WIDTH];
        for (int i = 0; i < ST7789_WIDTH * 2; i++) {
            soft_spi_write_byte(row_bytes[i]);
        }
    }
    gpio_set_level(s_cs_pin, 1);
#else
    for (int row = 0; row < ST7789_HEIGHT; row++) {
        memcpy(line_buf, &img_data[row * ST7789_WIDTH], ST7789_WIDTH * 2);
        spi_transaction_t t = {
            .length = ST7789_WIDTH * 16,
            .tx_buffer = line_buf
        };
        spi_device_polling_transmit(s_spi, &t);
    }
#endif
}

void st7789_show_vietqr(const char *qr_data, const char *product_name, float weight_kg, uint32_t total_price) {
    (void)product_name;
    (void)weight_kg;
    st7789_fill_screen(COLOR_WHITE);

    QRCode qrcode;
    static uint8_t qrcode_data[512];
    bool qr_ok = false;
    for (uint8_t v = 5; v <= 10; v++) {
        if (qrcode_getBufferSize(v) <= sizeof(qrcode_data) &&
            qrcode_initText(&qrcode, qrcode_data, v, ECC_LOW, qr_data) == 0) {
            qr_ok = true;
            break;
        }
    }

    if (qr_ok) {
        int scale = (qrcode.size <= 45) ? 4 : 3;
        int qr_px = qrcode.size * scale;
        int qr_x = (ST7789_WIDTH - qr_px) / 2;
        int qr_y = (200 - qr_px) / 2;
        if (qr_y < 4) qr_y = 4;
        st7789_draw_qr(&qrcode, qr_x, qr_y, scale);
    } else {
        st7789_draw_string(36, 92, "Loi tao QR", COLOR_RED, COLOR_WHITE, 2);
    }

    st7789_fill_rect(0, 202, ST7789_WIDTH, 38, COLOR_DARKBLUE);
    char buf[48];
    snprintf(buf, sizeof(buf), "TIEN: %lu d", (unsigned long)total_price);
    st7789_draw_string(16, 213, buf, COLOR_WHITE, COLOR_DARKBLUE, 2);
}

static void draw_thick_segment(int x0, int y0, int x1, int y1, int thickness, uint16_t color) {
    int steps = (abs(x1 - x0) > abs(y1 - y0)) ? abs(x1 - x0) : abs(y1 - y0);
    if (steps <= 0) steps = 1;
    int half = thickness / 2;
    for (int i = 0; i <= steps; i++) {
        int x = x0 + (x1 - x0) * i / steps;
        int y = y0 + (y1 - y0) * i / steps;
        st7789_fill_rect(x - half, y - half, thickness, thickness, color);
    }
}

void st7789_show_payment_success(uint32_t total_price) {
    const uint16_t EMERALD = 0x056A;
    const uint16_t DARK_GREEN = 0x0303;
    const uint16_t SLATE_GREY = 0x4A8B;

    st7789_fill_screen(COLOR_WHITE);

    int cx = 120, cy = 56, r = 32;
    for (int dy = -r; dy <= r; dy++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
        st7789_fill_rect(cx - dx, cy + dy, 2 * dx + 1, 1, EMERALD);
    }

    draw_thick_segment(105, 57, 115, 67, 5, COLOR_WHITE);
    draw_thick_segment(115, 67, 136, 46, 5, COLOR_WHITE);

    const char *title = "Thanh toán thành công";
    int t_x = (ST7789_WIDTH - measure_utf8(title)) / 2;
    if (t_x < 4) t_x = 4;
    draw_utf8(t_x, 108, title, EMERALD, COLOR_WHITE);

    char amt[32];
    if (total_price >= 1000) {
        snprintf(amt, sizeof(amt), "+%lu.%03lu đ",
                 (unsigned long)(total_price / 1000), (unsigned long)(total_price % 1000));
    } else {
        snprintf(amt, sizeof(amt), "+%lu đ", (unsigned long)total_price);
    }
    int amt_x = (ST7789_WIDTH - measure_utf8(amt)) / 2;
    if (amt_x < 4) amt_x = 4;
    draw_utf8(amt_x, 146, amt, DARK_GREEN, COLOR_WHITE);

    const char *thanks = "Cảm ơn quý khách";
    int th_x = (ST7789_WIDTH - measure_utf8(thanks)) / 2;
    if (th_x < 4) th_x = 4;
    draw_utf8(th_x, 192, thanks, SLATE_GREY, COLOR_WHITE);
}
