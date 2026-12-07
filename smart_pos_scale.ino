/**
 * =========================================================================================
 * HE THONG CAN TINH TIEN BAN LE THONG MINH TICH HOP THANH TOAN DONG VIETQR (SMART POS SCALE)
 * DE TAI MON: KY THUAT VI XU LY / HE THONG NHUNG - KHOA DIEN TU VIEN THONG (DUT)
 * NHOM THUC HIEN: POSEIDON (5 THANH VIEN)
 * GIANG VIEN HUONG DAN: THAY VIET
 * 
 * PHAN CUNG:
 * - Vi dieu khien: ESP32-C3 SuperMini (RISC-V 160MHz, WiFi/BLE)
 * - Can trong luong: Loadcell 5kg + Module ADC 24bit HX711
 * - Hien thi nguoi ban: Màn hình OLED 0.96 inch SSD1306 (I2C)
 * - Hien thi khach hang / Thanh toan: Màn hình màu TFT 2.8 inch ST7789 240x320 SPI
 * - Giao tiep nguoi - may: Rotary Encoder KY-040 (Núm xoay + Nút nhấn OK)
 * - Am thanh phan hoi: Passive Buzzer
 * =========================================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ST7789.h>
#include <HX711.h>
#include "qrcode.h"     // Thu vien qrcode cua ricmoo (nhe, toc do cao)
#include "config.h"
#include "VietQR.h"

// --- KHAI BAO THIET BI ---
Adafruit_SSD1306 displayOLED(128, 64, &Wire, -1);
Adafruit_ST7789 displayTFT = Adafruit_ST7789(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
HX711 scale;
QRCode qrcode;

// --- TRANG THAI HE THONG (FINITE STATE MACHINE) ---
enum SystemState {
    STATE_IDLE_WEIGHING,    // Cân liên tục, xoay núm chọn mặt hàng
    STATE_PAYMENT_QR,       // Đã ấn OK -> Chốt khối lượng, hiển thị VietQR và tổng tiền
    STATE_COMPLETED         // Đã thanh toán hoặc reset lượt mới
};

SystemState currentState = STATE_IDLE_WEIGHING;

// --- BIEN TOAN CUC ---
volatile int selectedIndex = 0;
volatile bool encoderRotated = false;
volatile int lastClkState = HIGH;

float currentWeightKg = 0.0f;
float lockedWeightKg = 0.0f;
unsigned long lockedTotalPrice = 0;
unsigned long orderCounter = 1001;

// Bo dem thoi gian
unsigned long lastWeightReadTime = 0;
unsigned long lastDisplayOledTime = 0;
unsigned long paymentStartTime = 0;

// Khai bao ngat Encoder
void IRAM_ATTR isrEncoder() {
    int clk = digitalRead(PIN_ENCODER_CLK);
    int dt = digitalRead(PIN_ENCODER_DT);
    if (clk != lastClkState && clk == LOW) {
        if (dt != clk) {
            selectedIndex = (selectedIndex + 1) % TOTAL_PRODUCTS;
        } else {
            selectedIndex = (selectedIndex - 1 + TOTAL_PRODUCTS) % TOTAL_PRODUCTS;
        }
        encoderRotated = true;
    }
    lastClkState = clk;
}

// Ham phat am thanh buzzer
void beep(int durationMs, int count = 1) {
    for (int i = 0; i < count; i++) {
        digitalWrite(PIN_BUZZER, LOW);  // Active LOW tren ESP32-C3 LED/Buzzer
        delay(durationMs);
        digitalWrite(PIN_BUZZER, HIGH);
        if (count > 1) delay(70);
    }
}

// --- VE GIAO DIEN MAN HINH TFT CHO KHACH HANG ---
void drawTftWelcome() {
    displayTFT.fillScreen(ST77XX_BLACK);
    
    // Header
    displayTFT.fillRect(0, 0, 240, 45, 0x033A); // Dark Cyan
    displayTFT.setTextColor(ST77XX_WHITE);
    displayTFT.setTextSize(2);
    displayTFT.setCursor(20, 15);
    displayTFT.print(MERCHANT_NAME);

    // Frame giua
    displayTFT.drawRoundRect(10, 55, 220, 200, 8, ST77XX_WHITE);
    displayTFT.setTextColor(ST77XX_GREEN);
    displayTFT.setTextSize(2);
    displayTFT.setCursor(30, 90);
    displayTFT.print("CAN BAN LE POS");

    displayTFT.setTextColor(ST77XX_YELLOW);
    displayTFT.setTextSize(1);
    displayTFT.setCursor(25, 130);
    displayTFT.print("TICH HOP THANH TOAN VIETQR");

    displayTFT.setTextColor(ST77XX_WHITE);
    displayTFT.setCursor(35, 170);
    displayTFT.print("Kinh chao Quy Khach!");
    displayTFT.setCursor(25, 190);
    displayTFT.print("Dat san pham len dia can...");

    // Footer
    displayTFT.fillRect(0, 280, 240, 40, 0x18C3);
    displayTFT.setTextColor(ST77XX_CYAN);
    displayTFT.setTextSize(1);
    displayTFT.setCursor(30, 295);
    displayTFT.print("Poseidon Team - DTU/DUT");
}

// Ve ma QR tren TFT
void drawTftPaymentQR(const String &qrData, const String &productName, float weight, unsigned long price) {
    displayTFT.fillScreen(ST77XX_WHITE);

    // Header do ruc ro
    displayTFT.fillRect(0, 0, 240, 40, ST77XX_RED);
    displayTFT.setTextColor(ST77XX_WHITE);
    displayTFT.setTextSize(2);
    displayTFT.setCursor(35, 12);
    displayTFT.print("QUET MA VIETQR");

    // Tao QR Code (Version 5: 37x37)
    uint8_t qrcodeData[qrcode_getBufferSize(5)];
    qrcode_initText(&qrcode, qrcodeData, 5, 0, qrData.c_str());

    // Ve QR o giua man hinh (Kich thuoc module = 4 pixel -> 37 * 4 = 148x148 px)
    int scaleFactor = 4;
    int qrX = (240 - (qrcode.size * scaleFactor)) / 2;
    int qrY = 50;

    for (uint8_t y = 0; y < qrcode.size; y++) {
        for (uint8_t x = 0; x < qrcode.size; x++) {
            if (qrcode_getModule(&qrcode, x, y)) {
                displayTFT.fillRect(qrX + x * scaleFactor, qrY + y * scaleFactor, scaleFactor, scaleFactor, ST77XX_BLACK);
            } else {
                displayTFT.fillRect(qrX + x * scaleFactor, qrY + y * scaleFactor, scaleFactor, scaleFactor, ST77XX_WHITE);
            }
        }
    }

    // Khung thong tin don hang phia duoi
    displayTFT.fillRect(0, 210, 240, 110, 0xF7BE); // Mau xam nhe
    displayTFT.drawRect(0, 210, 240, 110, ST77XX_RED);

    displayTFT.setTextColor(ST77XX_BLACK);
    displayTFT.setTextSize(1);
    displayTFT.setCursor(15, 220);
    displayTFT.printf("Mat hang: %s", productName.c_str());

    displayTFT.setCursor(15, 235);
    displayTFT.printf("Trong luong: %.3f kg", weight);

    displayTFT.setTextColor(ST77XX_RED);
    displayTFT.setTextSize(2);
    displayTFT.setCursor(15, 255);
    displayTFT.printf("TIEN: %lu d", price);

    displayTFT.setTextColor(ST77XX_BLUE);
    displayTFT.setTextSize(1);
    displayTFT.setCursor(15, 285);
    displayTFT.print("STK: MB Bank - Poseidon");
    displayTFT.setCursor(15, 300);
    displayTFT.print("Nhan nut OK de ket thuc");
}

// --- VE GIAO DIEN CHO NGUOI BAN TREN OLED 0.96 ---
void updateOledDisplay() {
    displayOLED.clearDisplay();
    displayOLED.setTextColor(SSD1306_WHITE);

    if (currentState == STATE_IDLE_WEIGHING) {
        // Tieu de
        displayOLED.setTextSize(1);
        displayOLED.setCursor(0, 0);
        displayOLED.print(">> SMART POS SCALE <<");
        displayOLED.drawFastHLine(0, 10, 128, SSD1306_WHITE);

        // San pham dang chon
        displayOLED.setCursor(0, 14);
        displayOLED.printf("[%02d] %s", selectedIndex + 1, CATALOG[selectedIndex].name);

        // Don gia
        displayOLED.setCursor(0, 26);
        displayOLED.printf("Gia: %lu d/kg", CATALOG[selectedIndex].price);

        // Khoi luong thuc te
        displayOLED.setTextSize(2);
        displayOLED.setCursor(0, 38);
        displayOLED.printf("%.3f kg", currentWeightKg);

        // Tam tinh
        unsigned long estimatedPrice = (unsigned long)(currentWeightKg * CATALOG[selectedIndex].price);
        displayOLED.setTextSize(1);
        displayOLED.setCursor(0, 56);
        displayOLED.printf("Tam tinh: %lu d", estimatedPrice);

    } else if (currentState == STATE_PAYMENT_QR) {
        displayOLED.setTextSize(1);
        displayOLED.setCursor(10, 2);
        displayOLED.print("** DANG CHO TT **");
        displayOLED.drawFastHLine(0, 12, 128, SSD1306_WHITE);

        displayOLED.setCursor(0, 18);
        displayOLED.printf("SP: %s", CATALOG[selectedIndex].name);

        displayOLED.setCursor(0, 30);
        displayOLED.printf("KL: %.3f kg", lockedWeightKg);

        displayOLED.setTextSize(2);
        displayOLED.setCursor(0, 44);
        displayOLED.printf("%lu d", lockedTotalPrice);
    }

    displayOLED.display();
}

// --- SETUP ---
void setup() {
    Serial.begin(115200);

    // Cau hinh GPIO Buzzer & Encoder
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, HIGH); // Tat buzzer (active low)

    pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
    pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
    pinMode(PIN_ENCODER_SW, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_CLK), isrEncoder, CHANGE);

    // Khoi tao I2C va OLED
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
    if (!displayOLED.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("Loi khoi tao OLED!");
    }
    displayOLED.clearDisplay();
    displayOLED.setTextSize(1);
    displayOLED.setTextColor(SSD1306_WHITE);
    displayOLED.setCursor(10, 25);
    displayOLED.print("Khoi dong...");
    displayOLED.display();

    // Khoi tao SPI va TFT ST7789
    // SPI pins: SCK = 6, MOSI = 7
    SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
    displayTFT.init(240, 320);
    displayTFT.setRotation(0); // Che do dung
    drawTftWelcome();

    // Khoi tao Loadcell HX711
    scale.begin(PIN_HX711_DT, PIN_HX711_SCK);
    scale.set_scale(LOADCELL_CALIBRATION_FACTOR);
    scale.tare(); // Tu dong tru bi luc khoi dong

    // Phat tieng bip khoi dong thanh cong
    beep(100, 2);
    Serial.println("He thong Can Ban Le POS san sang!");
}

// --- LOOP CHINH ---
void loop() {
    unsigned long now = millis();

    // 1. Doc khoi luong tu Loadcell (chu ky 200ms)
    if (now - lastWeightReadTime >= 200) {
        lastWeightReadTime = now;
        if (scale.is_ready()) {
            float rawWeight = scale.get_units(3); // Lay trung binh 3 mau
            if (rawWeight < 0.005f) rawWeight = 0.0f; // Khong tinh sai so nho
            currentWeightKg = rawWeight / 1000.0f;    // Chuyen ve kg
        }
    }

    // 2. Kiem tra nut nhan OK (Encoder SW) voi chong rung (Debounce)
    static unsigned long lastButtonPress = 0;
    if (digitalRead(PIN_ENCODER_SW) == LOW && (now - lastButtonPress > 300)) {
        lastButtonPress = now;

        if (currentState == STATE_IDLE_WEIGHING) {
            // Nguoi ban chot mat hang & can nang -> Chuyen sang man hinh thanh toan VietQR
            lockedWeightKg = currentWeightKg;
            if (lockedWeightKg <= 0.005f) {
                // Chua dat hang len can -> canh bao bip ngan
                beep(50, 3);
            } else {
                // Tinh tong tien va lam tron den 1000d
                unsigned long rawTotal = (unsigned long)(lockedWeightKg * CATALOG[selectedIndex].price);
                lockedTotalPrice = ((rawTotal + 500) / 1000) * 1000;
                if (lockedTotalPrice == 0) lockedTotalPrice = 1000;

                // Sinh noi dung chuyen khoan
                orderCounter++;
                String orderDesc = "CAN " + String(orderCounter);

                // Sinh chuoi VietQR EMVCo NAPAS
                String qrPayload = VietQR::generate(BANK_BIN, BANK_ACCOUNT_NUM, lockedTotalPrice, orderDesc);
                Serial.println("VietQR Payload: " + qrPayload);

                // Hien thi len TFT 2.8 inch
                drawTftPaymentQR(qrPayload, CATALOG[selectedIndex].name, lockedWeightKg, lockedTotalPrice);

                // Phat tieng bip chot don
                beep(150, 1);

                currentState = STATE_PAYMENT_QR;
                paymentStartTime = now;
            }
        } else if (currentState == STATE_PAYMENT_QR) {
            // Nhan tiep nut OK de xac nhan khach da tra tien xong -> Tro ve can tiep
            beep(80, 2);
            scale.tare(); // Tu dong tru bi ve 0
            drawTftWelcome();
            currentState = STATE_IDLE_WEIGHING;
        }
    }

    // 3. Tu dong quay ve sau 60 giay neu quen khong an thoat thanh toan
    if (currentState == STATE_PAYMENT_QR && (now - paymentStartTime > 60000)) {
        drawTftWelcome();
        currentState = STATE_IDLE_WEIGHING;
    }

    // 4. Cap nhat hien thi OLED (chu ky 150ms hoac khi xoay encoder)
    if (encoderRotated || (now - lastDisplayOledTime >= 150)) {
        encoderRotated = false;
        lastDisplayOledTime = now;
        updateOledDisplay();
    }
}
