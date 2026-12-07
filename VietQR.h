#ifndef VIETQR_H
#define VIETQR_H

#include <Arduino.h>

/**
 * @brief Thu vien tinh toan chuoi VietQR dong theo chuan EMVCo NAPAS 24/7
 * Hoat dong offline 100% tren ESP32 ma khong can ket noi Internet!
 */

class VietQR {
private:
    // Tinh ma CRC16-CCITT (Polynomial 0x1021, Init 0xFFFF)
    static uint16_t calculateCRC16(const String &data) {
        uint16_t crc = 0xFFFF;
        for (unsigned int i = 0; i < data.length(); i++) {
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

    // Dinh dang tag EMVCo: Tag ID (2 ky tu) + Length (2 ky tu) + Value
    static String formatTLV(const String &tag, const String &value) {
        char lenStr[3];
        snprintf(lenStr, sizeof(lenStr), "%02d", value.length());
        return tag + String(lenStr) + value;
    }

public:
    /**
     * @brief Sinh chuoi VietQR dong chuyen khoan ngan hang
     * @param bankBin Ma BIN ngan hang (vi du MB Bank: 970422, Vietcombank: 970436, Techcombank: 970407)
     * @param accountNumber So tai khoan ngan hang nguoi nhan
     * @param amount So tien can thanh toan (VND)
     * @param orderDescription Noi dung chuyen khoan (khong dau, toi da 25 ky tu)
     */
    static String generate(const String &bankBin, const String &accountNumber, unsigned long amount, const String &orderDescription) {
        // Tag 00: Payload Format Indicator (01)
        String payload = formatTLV("00", "01");

        // Tag 01: Point of Initiation Method (12 = Dynamic QR)
        payload += formatTLV("01", "12");

        // Tag 38: Merchant Account Information (NAPAS VietQR)
        // Sub-tag 00: GUID NAPAS "A000000727"
        String sub00 = formatTLV("00", "A000000727");
        // Sub-tag 01: Benificiary Org (Bank Bin + Account Number)
        String benificiary = formatTLV("00", bankBin) + formatTLV("01", accountNumber);
        String sub01 = formatTLV("01", benificiary);
        // Sub-tag 02: Service code (QRIBFTTC - Chuyen nhanh 247 den STK)
        String sub02 = formatTLV("02", "QRIBFTTC");
        
        String tag38Value = sub00 + sub01 + sub02;
        payload += formatTLV("38", tag38Value);

        // Tag 53: Transaction Currency (704 = VND)
        payload += formatTLV("53", "704");

        // Tag 54: Transaction Amount
        if (amount > 0) {
            payload += formatTLV("54", String(amount));
        }

        // Tag 58: Country Code (VN)
        payload += formatTLV("58", "VN");

        // Tag 62: Additional Data Field Template (Bill Number / Purpose)
        if (orderDescription.length() > 0) {
            String sub08 = formatTLV("08", orderDescription);
            payload += formatTLV("62", sub08);
        }

        // Tag 63: CRC16 checksum placeholder
        payload += "6304";
        
        // Tinh toan CRC16
        uint16_t crcValue = calculateCRC16(payload);
        char crcHex[5];
        snprintf(crcHex, sizeof(crcHex), "%04X", crcValue);

        return payload + String(crcHex);
    }
};

#endif
