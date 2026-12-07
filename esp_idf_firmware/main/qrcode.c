#include "qrcode.h"
#include <string.h>

/**
 * Full ISO/IEC 18004 QR Code Generator (Versions 1-8, Byte mode, ECC_LOW)
 * Khong cap phat dong (Zero malloc), toi uu cho vi dieu khien ESP32-C3.
 */

typedef struct {
    uint32_t bit_offset;
    uint8_t *data;
    size_t capacity;
} bit_buf_t;

static void bb_init(bit_buf_t *bb, uint8_t *buf, size_t cap) {
    bb->bit_offset = 0;
    bb->data = buf;
    bb->capacity = cap;
    memset(buf, 0, cap);
}

static void bb_append(bit_buf_t *bb, uint32_t val, uint8_t bits) {
    for (int8_t i = bits - 1; i >= 0; i--) {
        if ((bb->bit_offset >> 3) >= bb->capacity) return;
        if (val & (1U << i)) {
            bb->data[bb->bit_offset >> 3] |= (0x80 >> (bb->bit_offset & 7));
        }
        bb->bit_offset++;
    }
}

// Bang thong so cho ECC_LOW (Version 1 -> 8)
static const uint16_t TOTAL_DATA_CW[]   = { 0, 19, 34, 55, 80, 108, 136, 156, 194 };
static const uint8_t  ECC_CW_PER_BLK[]  = { 0,  7, 10, 15, 20,  26,  18,  20,  24 };
static const uint8_t  NUM_BLOCKS[]      = { 0,  1,  1,  1,  1,   1,   2,   2,   2 };
static const uint8_t  ALIGN_POS[9][3]   = {
    {0, 0, 0},
    {0, 0, 0},       // V1
    {6, 18, 0},      // V2
    {6, 22, 0},      // V3
    {6, 26, 0},      // V4
    {6, 30, 0},      // V5
    {6, 34, 0},      // V6
    {6, 22, 38},     // V7
    {6, 24, 42}      // V8
};

// Nhan trong truong huu han GF(2^8) voi da thuc nguyen thuy 0x11D
static uint8_t gf_mul(uint8_t x, uint8_t y) {
    uint8_t z = 0;
    for (int i = 7; i >= 0; i--) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((y >> i) & 1) * x;
    }
    return z;
}

// Sinh da thuc sinh Reed-Solomon bac n
static void rs_compute_divisor(int degree, uint8_t *result) {
    memset(result, 0, degree);
    result[degree - 1] = 1;
    uint8_t root = 1;
    for (int i = 0; i < degree; i++) {
        for (int j = 0; j < degree; j++) {
            result[j] = gf_mul(result[j], root);
            if (j + 1 < degree) {
                result[j] ^= result[j + 1];
            }
        }
        root = gf_mul(root, 0x02);
    }
}

// Tinh cac byte sua loi Reed-Solomon cho 1 block du lieu
static void rs_compute_remainder(const uint8_t *data, int data_len,
                                 const uint8_t *divisor, int degree,
                                 uint8_t *result) {
    memset(result, 0, degree);
    for (int i = 0; i < data_len; i++) {
        uint8_t factor = data[i] ^ result[0];
        memmove(result, result + 1, degree - 1);
        result[degree - 1] = 0;
        for (int j = 0; j < degree; j++) {
            result[j] ^= gf_mul(divisor[j], factor);
        }
    }
}

uint16_t qrcode_getBufferSize(uint8_t version) {
    uint8_t size = version * 4 + 17;
    return (size * size + 7) / 8;
}

bool qrcode_getModule(QRCode *qrcode, uint8_t x, uint8_t y) {
    if (x >= qrcode->size || y >= qrcode->size) return false;
    uint32_t offset = y * qrcode->size + x;
    return (qrcode->modules[offset >> 3] & (0x80 >> (offset & 7))) != 0;
}

static void set_module(QRCode *qrcode, uint8_t x, uint8_t y, bool val) {
    if (x >= qrcode->size || y >= qrcode->size) return;
    uint32_t offset = y * qrcode->size + x;
    if (val) {
        qrcode->modules[offset >> 3] |= (0x80 >> (offset & 7));
    } else {
        qrcode->modules[offset >> 3] &= ~(0x80 >> (offset & 7));
    }
}

static void set_function_module(QRCode *qrcode, uint8_t *is_func, uint8_t x, uint8_t y, bool val) {
    set_module(qrcode, x, y, val);
    uint32_t offset = y * qrcode->size + x;
    is_func[offset >> 3] |= (0x80 >> (offset & 7));
}

static bool get_is_func(QRCode *qrcode, const uint8_t *is_func, uint8_t x, uint8_t y) {
    uint32_t offset = y * qrcode->size + x;
    return (is_func[offset >> 3] & (0x80 >> (offset & 7))) != 0;
}

static void draw_finder(QRCode *qrcode, uint8_t *is_func, int x, int y) {
    for (int dy = -1; dy <= 7; dy++) {
        for (int dx = -1; dx <= 7; dx++) {
            int px = x + dx;
            int py = y + dy;
            if (px < 0 || px >= qrcode->size || py < 0 || py >= qrcode->size) continue;
            bool dark = (dx >= 0 && dx <= 6 && dy >= 0 && dy <= 6) &&
                        (dx == 0 || dx == 6 || dy == 0 || dy == 6 ||
                         (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4));
            set_function_module(qrcode, is_func, (uint8_t)px, (uint8_t)py, dark);
        }
    }
}

static void draw_alignment(QRCode *qrcode, uint8_t *is_func, uint8_t cx, uint8_t cy) {
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            int dist = (dx < 0 ? -dx : dx);
            int d_y = (dy < 0 ? -dy : dy);
            if (d_y > dist) dist = d_y;
            bool dark = (dist != 1);
            set_function_module(qrcode, is_func, (uint8_t)(cx + dx), (uint8_t)(cy + dy), dark);
        }
    }
}

static void draw_format_bits(QRCode *qrcode, uint8_t *is_func, uint8_t mask) {
    // ECC_LOW = 01 (2 bits), Mask = 3 bits
    uint32_t data = (0x01 << 3) | (mask & 0x07);
    uint32_t rem = data;
    for (int i = 0; i < 10; i++) {
        rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    }
    uint32_t bits = ((data << 10) | rem) ^ 0x5412;

    // Ve quanh Finder tren-trai
    for (int i = 0; i <= 5; i++) {
        set_function_module(qrcode, is_func, 8, i, ((bits >> i) & 1) != 0);
    }
    set_function_module(qrcode, is_func, 8, 7, ((bits >> 6) & 1) != 0);
    set_function_module(qrcode, is_func, 8, 8, ((bits >> 7) & 1) != 0);
    set_function_module(qrcode, is_func, 7, 8, ((bits >> 8) & 1) != 0);
    for (int i = 9; i < 15; i++) {
        set_function_module(qrcode, is_func, (uint8_t)(14 - i), 8, ((bits >> i) & 1) != 0);
    }

    // Ve quanh Finder duoi-trai & tren-phai
    for (int i = 0; i < 8; i++) {
        set_function_module(qrcode, is_func, (uint8_t)(qrcode->size - 1 - i), 8, ((bits >> i) & 1) != 0);
    }
    for (int i = 8; i < 15; i++) {
        set_function_module(qrcode, is_func, 8, (uint8_t)(qrcode->size - 15 + i), ((bits >> i) & 1) != 0);
    }
    set_function_module(qrcode, is_func, 8, (uint8_t)(qrcode->size - 8), true);
}

static void draw_version_bits(QRCode *qrcode, uint8_t *is_func) {
    if (qrcode->version < 7) return;
    uint32_t rem = qrcode->version;
    for (int i = 0; i < 12; i++) {
        rem = (rem << 1) ^ ((rem >> 11) * 0x1F25);
    }
    uint32_t bits = ((uint32_t)qrcode->version << 12) | rem;
    for (int i = 0; i < 18; i++) {
        bool bit = ((bits >> i) & 1) != 0;
        uint8_t a = qrcode->size - 11 + (i % 3);
        uint8_t b = i / 3;
        set_function_module(qrcode, is_func, a, b, bit);
        set_function_module(qrcode, is_func, b, a, bit);
    }
}

int8_t qrcode_initText(QRCode *qrcode, uint8_t *modules, uint8_t version, uint8_t ecc, const char *data) {
    (void)ecc; // Luon dung ECC_LOW de toi da dung luong luu chuoi VietQR
    if (!qrcode || !modules || !data || version < 1 || version > 8) return -1;

    size_t text_len = strlen(data);
    uint16_t data_cw_cap = TOTAL_DATA_CW[version];
    if (text_len + 3 > data_cw_cap) return -1; // Qua dai cho version nay

    qrcode->version = version;
    qrcode->size = version * 4 + 17;
    qrcode->ecc = ECC_LOW;
    qrcode->mode = 4; // 8-bit byte
    qrcode->modules = modules;

    uint16_t buf_bytes = qrcode_getBufferSize(version);
    memset(modules, 0, buf_bytes);

    uint8_t is_func[320]; // Du cho toi da Version 8 (49*49/8 = 301 bytes)
    memset(is_func, 0, buf_bytes);

    // 1. Ve cac mau dinh vi (Finder, Timing, Alignment, Format, Version)
    for (uint8_t i = 0; i < qrcode->size; i++) {
        set_function_module(qrcode, is_func, 6, i, (i % 2 == 0));
        set_function_module(qrcode, is_func, i, 6, (i % 2 == 0));
    }
    draw_finder(qrcode, is_func, 0, 0);
    draw_finder(qrcode, is_func, qrcode->size - 7, 0);
    draw_finder(qrcode, is_func, 0, qrcode->size - 7);

    // Alignment patterns
    uint8_t num_align = (version >= 7) ? 3 : (version >= 2 ? 2 : 0);
    for (uint8_t i = 0; i < num_align; i++) {
        for (uint8_t j = 0; j < num_align; j++) {
            if ((i == 0 && j == 0) ||
                (i == 0 && j == num_align - 1) ||
                (i == num_align - 1 && j == 0)) {
                continue; // Bo qua 3 goc da co Finder
            }
            draw_alignment(qrcode, is_func, ALIGN_POS[version][i], ALIGN_POS[version][j]);
        }
    }

    draw_format_bits(qrcode, is_func, 0); // Dung Mask 0
    draw_version_bits(qrcode, is_func);

    // 2. Dong goi du lieu 8-bit byte + padding 0xEC / 0x11
    uint8_t data_cw[200];
    bit_buf_t bb;
    bb_init(&bb, data_cw, sizeof(data_cw));

    bb_append(&bb, 0x04, 4);                // Mode: Byte
    bb_append(&bb, (uint32_t)text_len, 8);  // Count (8 bit cho V1-V9)
    for (size_t i = 0; i < text_len; i++) {
        bb_append(&bb, (uint8_t)data[i], 8);
    }

    uint32_t total_data_bits = (uint32_t)data_cw_cap * 8;
    uint32_t term_bits = total_data_bits - bb.bit_offset;
    if (term_bits > 4) term_bits = 4;
    bb_append(&bb, 0, (uint8_t)term_bits);
    while (bb.bit_offset % 8 != 0) bb_append(&bb, 0, 1);

    uint8_t pad_toggle = 0;
    while (bb.bit_offset < total_data_bits) {
        bb_append(&bb, pad_toggle ? 0x11 : 0xEC, 8);
        pad_toggle ^= 1;
    }

    // 3. Tinh ma sua loi Reed-Solomon & xen ke cac block (Interleaving)
    uint8_t n_blocks = NUM_BLOCKS[version];
    uint8_t ecc_len = ECC_CW_PER_BLK[version];
    uint8_t blk_data_len = data_cw_cap / n_blocks; // Cac version 1..8 ECC_LOW chia het hoan toan

    uint8_t rs_div[32];
    rs_compute_divisor(ecc_len, rs_div);

    uint8_t ecc_blocks[4][32];
    for (uint8_t b = 0; b < n_blocks; b++) {
        rs_compute_remainder(&data_cw[b * blk_data_len], blk_data_len, rs_div, ecc_len, ecc_blocks[b]);
    }

    uint8_t final_cw[260];
    uint16_t fcw_len = 0;
    for (uint8_t i = 0; i < blk_data_len; i++) {
        for (uint8_t b = 0; b < n_blocks; b++) {
            final_cw[fcw_len++] = data_cw[b * blk_data_len + i];
        }
    }
    for (uint8_t i = 0; i < ecc_len; i++) {
        for (uint8_t b = 0; b < n_blocks; b++) {
            final_cw[fcw_len++] = ecc_blocks[b][i];
        }
    }

    // 4. Dien du lieu zig-zag va ap dung Mask 0: (x + y) % 2 == 0
    uint32_t bit_idx = 0;
    uint32_t total_bits = (uint32_t)fcw_len * 8;
    int8_t dir = -1;
    int16_t row = qrcode->size - 1;
    for (int16_t right = qrcode->size - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        while (row >= 0 && row < qrcode->size) {
            for (int i = 0; i < 2; i++) {
                uint8_t x = (uint8_t)(right - i);
                uint8_t y = (uint8_t)row;
                if (!get_is_func(qrcode, is_func, x, y)) {
                    bool dark = false;
                    if (bit_idx < total_bits) {
                        dark = (final_cw[bit_idx >> 3] & (0x80 >> (bit_idx & 7))) != 0;
                        bit_idx++;
                    }
                    if ((x + y) % 2 == 0) {
                        dark = !dark;
                    }
                    set_module(qrcode, x, y, dark);
                }
            }
            row += dir;
        }
        dir = -dir;
        row += dir;
    }

    return 0;
}
