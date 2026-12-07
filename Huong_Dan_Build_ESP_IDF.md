# HƯỚNG DẪN BUILD & NẠP CODE ESP-IDF (C THUẦN)

**Dự án:** Smart POS Scale (ESP-IDF Pure C)  
**Môn:** Kỹ thuật Vi xử lý (KTVXL) - Giảng viên: Thầy Việt  
**Nhóm:** POSEIDON (5 thành viên)  
**Thư mục dự án:** `C:\DAIHOC\KTVXL\smart_pos_scale\esp_idf_firmware\`

---

## 1. CÁC CÁCH BUILD & NẠP CODE

### CÁCH 1: Dùng lệnh trực tiếp trên Terminal ESP-IDF (CMD / PowerShell)
1. Mở **ESP-IDF 5.x CMD** (hoặc chạy `. $HOME/esp/esp-idf/export.ps1`).
2. Di chuyển đến thư mục dự án:
   ```powershell
   cd C:\DAIHOC\KTVXL\smart_pos_scale\esp_idf_firmware
   ```
3. Đặt target cho chip ESP32-C3:
   ```powershell
   idf.py set-target esp32c3
   ```
4. Biên dịch mã nguồn (Build):
   ```powershell
   idf.py build
   ```
5. Cắm cáp Type-C vào ESP32-C3 SuperMini và nạp firmware:
   ```powershell
   idf.py -p COMx flash monitor
   ```
   *(Thay `COMx` bằng cổng COM nhận diện trong Device Manager, ví dụ `COM3`)*

---

### CÁCH 2: Dùng VS Code với ESP-IDF Extension
1. Mở thư mục `C:\DAIHOC\KTVXL\smart_pos_scale\esp_idf_firmware` trong VS Code.
2. Nhìn thanh trạng thái (Status Bar) dưới đáy VS Code:
   - Click chọn Target: **ESP32-C3**.
   - Click chọn Cổng COM: **COMx**.
   - Click nút **Build** (biểu tượng hình cờ lê 🔧).
   - Click nút **Flash** (biểu tượng hình tia sét ⚡) để nạp code.
   - Click nút **Monitor** (biểu tượng hình màn hình máy tính 🖥️) để xem log Serial.

---

## 2. CẤU TRÚC MÃ NGUỒN C TRONG DỰ ÁN

| Tệp tin | Ngôn ngữ | Vai trò chức năng |
| :--- | :---: | :--- |
| `main/main.c` | C | Quản lý FreeRTOS Task cân nặng, hàng đợi sự kiện (Event Queue), ngắt ngoài ISR cho Rotary Encoder & nút OK, máy trạng thái FSM |
| `main/config.h` | C | Bảng định nghĩa chân GPIO ESP32-C3 SuperMini, danh mục 10 mặt hàng, cấu hình tài khoản MB Bank |
| `main/vietqr.c / .h` | C | Thuật toán sinh chuỗi TLV chuẩn EMVCo NAPAS 24/7 và mã kiểm dư CRC16-CCITT chạy Offline |
| `main/qrcode.c / .h` | C | Thuật toán sinh ma trận QR Code nhúng siêu nhẹ |
| `main/hx711.c / .h` | C | Driver đọc ADC 24-bit cho Loadcell 5kg qua bit-banging, bộ lọc trung vị (Median Filter) và hàm Tare |
| `main/ssd1306.c / .h`| C | Driver I2C Master điều khiển OLED 0.96", font chữ số cân to rõ cho người bán |
| `main/st7789.c / .h` | C | Driver SPI Master tốc độ 40MHz cho TFT 2.8", vẽ VietQR độ phân giải cao và số tiền cho khách |
