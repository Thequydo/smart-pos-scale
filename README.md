# MÃ NGUỒN DỰ ÁN: CÂN TÍNH TIỀN BÁN LẺ THÔNG MINH TÍCH HỢP VIETQR (SMART POS SCALE)

- **Môn học:** Kỹ thuật Vi xử lý (ĐHBK – ĐHĐN)
- **Giảng viên hướng dẫn:** Thầy Việt
- **Nhóm thực hiện:** **Nhóm POSEIDON**
  1. Lê Nguyễn Trường Giang
  2. Ngô Quang Thế
  3. Lê Anh Khoa
  4. Võ Hoàng Anh Vin
  5. Phan Văn Đức Hiếu

---

## 1. SƠ ĐỒ PHÂN CHÂN PHẦN CỨNG (ESP32-C3-DevKitM-1)

Khớp theo cấu hình tại `esp_idf_firmware/main/config.h`:

| Thiết bị ngoại vi | Giao tiếp | Chân tín hiệu trên ESP32-C3 | Ghi chú cấu hình |
| :--- | :---: | :--- | :--- |
| **LCD 1602 I2C** *(hiển thị người bán)* | I2C (`I2C_NUM_0`, `400 kHz`) | `SDA = GPIO 7`, `SCL = GPIO 8` | Nguồn `+5V`, địa chỉ `0x27` / `0x3F` |
| **TFT 1.54" ST7789** *(240×240, hiển thị khách hàng)* | SPI (`SPI2_HOST`, `4 MHz`) | `SCK = GPIO 2`, `MOSI = GPIO 3`, `CS = GPIO 10`, `DC = GPIO 1`, `RST = GPIO 0` | Nguồn `+3.3V`, `BL = 3.3V` |
| **HX711 + Loadcell 5 kg** | GPIO 2 dây | `DT = GPIO 5`, `SCK = GPIO 6` | Nguồn `+5V`, `LOADCELL_CALIBRATION_FACTOR = 420.0983f` |
| **Rotary Encoder KY-040** | GPIO Input (Pull-up) | `CLK = GPIO 4`, `DT = GPIO 18`, `SW = GPIO 19` | Nguồn `+3.3V`, lấy mẫu timer 1 kHz |

---

## 2. CẤU TRÚC MÃ NGUỒN

```text
.
├── README.md                              # Tài liệu hướng dẫn biên dịch, sơ đồ chân & vận hành
└── esp_idf_firmware/                      # Mã nguồn Firmware ESP-IDF v5.3.1 (Ngôn ngữ C)
    ├── CMakeLists.txt
    ├── partitions.csv
    ├── sdkconfig
    └── main/
        ├── CMakeLists.txt
        ├── main.c                         # Chương trình chính: FSM, FreeRTOS task, ISR/Timer Encoder
        ├── config.h                       # Cấu hình chân GPIO, hệ số Loadcell, danh mục hàng hóa, tài khoản VietQR
        ├── local_config.example.h         # Mẫu cấu hình riêng tư (tạo local_config.h khi build thật)
        ├── hx711.c / hx711.h              # Driver ADC 24-bit HX711, lọc trung vị & tự động Tare
        ├── lcd_i2c.c / lcd_i2c.h          # Driver I2C điều khiển màn hình LCD 1602
        ├── st7789.c / st7789.h            # Driver SPI điều khiển màn hình TFT ST7789 240×240
        ├── vietqr.c / vietqr.h            # Sinh chuỗi VietQR chuẩn EMVCo NAPAS 24/7 & CRC16-CCITT (Offline)
        ├── qrcode.c / qrcode.h            # Thuật toán tạo ma trận QR Code
        ├── web_server.c / web_server.h    # Wi-Fi SoftAP thuần, HTTP Server quản trị đơn hàng, doanh thu & xuất CSV
        ├── vn_font.h                      # Bảng font tiếng Việt hiển thị trên TFT ST7789
        ├── product_images.h               # Dữ liệu ảnh sản phẩm RGB565 nhúng
        └── qr_image.h                     # Ảnh màn hình chào mặc định RGB565
```

---

## 3. HƯỚNG DẪN BIÊN DỊCH & NẠP FIRMWARE (ESP-IDF v5.3.1)

### Cách 1: Dùng ESP-IDF Terminal (CMD / PowerShell)
1. Kích hoạt môi trường **ESP-IDF v5.3.1** (mở ESP-IDF PowerShell/CMD hoặc chạy `export.ps1`).
2. Di chuyển vào thư mục firmware:
   ```powershell
   cd esp_idf_firmware
   ```
3. Chọn chip đích (nếu build lần đầu trên máy mới):
   ```powershell
   idf.py set-target esp32c3
   ```
4. Biên dịch mã nguồn:
   ```powershell
   idf.py build
   ```
5. Cắm cáp USB vào cổng UART trên ESP32-C3-DevKitM-1 và nạp firmware (thay `COMx` bằng cổng thực tế):
   ```powershell
   idf.py -p COMx flash monitor
   ```

### Cách 2: Dùng VS Code (ESP-IDF Extension)
1. Mở thư mục `esp_idf_firmware` trong VS Code.
2. Trên thanh trạng thái bên dưới, chọn Target `esp32c3` và cổng `COMx`.
3. Nhấn lần lượt **Build** -> **Flash** -> **Monitor**.

---

## 4. TRUY CẬP WEB SERVER QUẢN TRỊ BÁN HÀNG (ACCESS POINT THUẦN)

Khi thiết bị khởi động, ESP32-C3 phát điểm truy cập Wi-Fi riêng (SoftAP):
- **Tên Wi-Fi (SSID):** `POSEIDON_POS_SCALE`
- **Mật khẩu:** `12345678` (có thể đổi trong `esp_idf_firmware/main/local_config.h`)
- **Địa chỉ Web quản trị:** `http://192.168.4.1`

Trên giao diện Web có thể theo dõi cân nặng theo thời gian thực, xem thống kê doanh thu/lịch sử đơn hàng (lưu NVS), đồng bộ thời gian từ thiết bị truy cập và tải báo cáo `export.csv`.
