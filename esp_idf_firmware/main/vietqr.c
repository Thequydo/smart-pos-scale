#include "vietqr.h"
#include <stdio.h>
#include <string.h>

uint16_t vietqr_crc16(const char *data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; i++) {
        crc ^= (uint16_t)((uint8_t)data[i]) << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

static int append_tlv(char *buf, size_t max_len, size_t *offset, const char *tag, const char *val) {
    size_t val_len = strlen(val);
    int written = snprintf(buf + *offset, max_len - *offset, "%s%02u%s", tag, (unsigned int)val_len, val);
    if (written < 0 || (size_t)written >= max_len - *offset) {
        return -1;
    }
    *offset += written;
    return 0;
}

int vietqr_generate(char *out_buf, size_t out_buf_size, 
                    const char *bank_bin, const char *account_num, 
                    uint32_t amount, const char *order_desc) {
    if (!out_buf || out_buf_size < 128) return -1;

    size_t offset = 0;
    out_buf[0] = '\0';

    // Tag 00: Payload Format Indicator ("01")
    if (append_tlv(out_buf, out_buf_size, &offset, "00", "01") != 0) return -1;

    // Tag 01: Point of Initiation Method ("12" = Dynamic QR)
    if (append_tlv(out_buf, out_buf_size, &offset, "01", "12") != 0) return -1;

    // Tag 38: Merchant Account Information (NAPAS 24/7)
    char tag38_val[128];
    size_t t38_off = 0;
    // Sub-tag 00: GUID NAPAS "A000000727"
    append_tlv(tag38_val, sizeof(tag38_val), &t38_off, "00", "A000000727");
    
    // Sub-tag 01: Beneficiary (Bank BIN + Account Number)
    char benef_val[64];
    size_t ben_off = 0;
    append_tlv(benef_val, sizeof(benef_val), &ben_off, "00", bank_bin);
    append_tlv(benef_val, sizeof(benef_val), &ben_off, "01", account_num);
    append_tlv(tag38_val, sizeof(tag38_val), &t38_off, "01", benef_val);

    // Sub-tag 02: Service Code "QRIBFTTC" (Chuyen nhanh 24/7 den STK)
    append_tlv(tag38_val, sizeof(tag38_val), &t38_off, "02", "QRIBFTTC");

    if (append_tlv(out_buf, out_buf_size, &offset, "38", tag38_val) != 0) return -1;

    // Tag 53: Transaction Currency (704 = VND)
    if (append_tlv(out_buf, out_buf_size, &offset, "53", "704") != 0) return -1;

    // Tag 54: Transaction Amount
    if (amount > 0) {
        char amt_str[16];
        snprintf(amt_str, sizeof(amt_str), "%lu", (unsigned long)amount);
        if (append_tlv(out_buf, out_buf_size, &offset, "54", amt_str) != 0) return -1;
    }

    // Tag 58: Country Code ("VN")
    if (append_tlv(out_buf, out_buf_size, &offset, "58", "VN") != 0) return -1;

    // Tag 62: Additional Data Field (Order description)
    if (order_desc && strlen(order_desc) > 0) {
        char tag62_val[64];
        size_t t62_off = 0;
        append_tlv(tag62_val, sizeof(tag62_val), &t62_off, "08", order_desc);
        if (append_tlv(out_buf, out_buf_size, &offset, "62", tag62_val) != 0) return -1;
    }

    // Tag 63: CRC16 Checksum prefix ("6304")
    if (offset + 8 >= out_buf_size) return -1;
    strcat(out_buf, "6304");
    offset += 4;

    // Calculate CRC16
    uint16_t crc = vietqr_crc16(out_buf, offset);
    snprintf(out_buf + offset, out_buf_size - offset, "%04X", crc);

    return 0;
}
