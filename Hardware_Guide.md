# HƯỚNG DẪN LẮP RÁP, HÀN MẠCH BOARD LỖ & ĐÓNG GÓI CÂN POS THÔNG MINH

## 1. SƠ ĐỒ KẾT NỐI CHÂN CHI TIẾT (ESP32-C3-DEVKITM-1)

Vi điều khiển sử dụng là **ESP32-C3-DevKitM-1** (giữ trống `IO20/IO21` cho cổng UART0 Monitor nạp code & xem log).

### Bảng tra cứu chân kết nối (Wiring Table)

| Linh Kiện | Chân Trên Module | Chân Trên DevKitM-1 | Ghi Chú Kỹ Thuật |
| :--- | :--- | :--- | :--- |
| **Màn hình OLED 0.96"** | `GND` | `GND` | Nối mass chung |
| | `VCC` | `3V3` | Nguồn 3.3V |
| | `SCL` | **`IO5`** | Chuẩn phần cứng I2C SCL |
| | `SDA` | **`IO4`** | Chuẩn phần cứng I2C SDA |
| **Màn hình TFT 2.8"** | `GND` | `GND` | Nối mass chung |
| | `VCC` | `3V3` | Cấp nguồn 3.3V nuôi màn hình |
| | `SCL / SCK` | **`IO6`** | Hardware SPI Clock (40MHz) |
| | `SDA / MOSI` | **`IO7`** | Hardware SPI MOSI (Data) |
| | `RES / RST` | **`RST`** *(hoặc `3V3`)* | Reset màn hình (`GPIO_NUM_NC` trong code) |
| | `DC` | **`IO3`** | Chuyển chế độ Data / Lệnh |
| | `CS` | **`IO10`** | Chip Select ST7789 |
| | `BLK / LED` | `3V3` | Đèn nền luôn sáng |
| **Cảm biến HX711** | `VCC` | **`5V`** | Cấp 5V cho mạch ổn áp Q2 chạy ổn định |
| | `GND` | `GND` | Mass chung |
| | `DT` | **`IO0`** | Dữ liệu cân nặng |
| | `SCK` | **`IO1`** | Xung nhịp đọc ADC |
| **Rotary Encoder** | `GND` | `GND` | Mass chung |
| | `+ / VCC` | `3V3` | Nguồn nuôi Encoder |
| | `CLK` | **`IO2`** | Tín hiệu xung A |
| | `DT` | **`IO8`** | Tín hiệu xung B |
| | `SW` | **`IO9`** | Nút ấn "OK" chốt đơn (không giữ khi bật nguồn) |

---

## 2. NGUYÊN LÝ LẮP ĐẶT CƠ KHÍ LOADCELL 5KG (TRỌNG TÂM ĐỘ CHÍNH XÁC)

Loadcell thanh nhôm là dạng **dầm công xôn (Cantilever beam)** uốn kép. Muốn cân nhạy và chính xác, **TUYỆT ĐỐI KHÔNG ĐƯỢC ĐẶT THÂN LOADCELL TỰA TRỰC TIẾP LÊN MẶT PHẲNG**.

```
                [ ĐĨA CÂN BẰNG MICA / NHỰA ]
                     |              |
                (Ốc M5)           (Ốc M5)
                [Đệm 3mm]        [Đệm 3mm]
               +---------------------------+
               |  (O)                 ( )  |  <--- Thân Loadcell 5kg
               |  (O)                 ( )  |       (Mũi tên dán nhãn trỏ XUỐNG)
               +---------------------------+
                                  |     |
                              (Ốc M4) (Ốc M4)
                              [Đệm 3mm] [Đệm 3mm]
               =============================  <--- ĐÁY HỘP CÂN CỐ ĐỊNH
```

### Các bước lắp Loadcell:
1. **Đế dưới:** Bắt 2 ốc M4 xuyên qua đáy hộp cân, lót 2 long đền/trụ đệm 3mm rồi mới siết vào 2 lỗ M4 ở đầu cố định của Loadcell.
2. **Đĩa cân trên:** Lót 2 long đền/trụ đệm 3mm lên 2 lỗ M5 ở đầu tự do của Loadcell, sau đó bắt đĩa cân bằng 2 ốc M5 từ trên xuống.
3. **Khe hở tự do:** Kiểm tra bằng mắt thường: Thân Loadcell và đĩa cân phải có khe hở cách đáy hộp ít nhất 2mm-3mm. Đĩa cân khi ấn xuống không được quẹt vào thành hộp!
4. **Nối dây Loadcell vào HX711:**
   - Dây **Đỏ (E+)** -> Chân `E+` HX711
   - Dây **Đen (E-)** -> Chân `E-` HX711
   - Dây **Trắng (A-)** -> Chân `A-` HX711
   - Dây **Xanh lá (A+)** -> Chân `A+` HX711

---

## 3. THIẾT KẾ & HÀN BOARD LỖ (PERFBOARD) GỌN GÀNG, CHUYÊN NGHIỆP

Để không bị trừ điểm vì dây nhợ lộn xộn, nhóm áp dụng kỹ thuật **Hàn Socket Header**:

1. **Không hàn chết ESP32 và HX711 lên phíp:**
   - Cắt thanh **Hàng rào cái (Female Header)** thành 2 đoạn 8 chân cắm vừa khít 2 hàng chân của ESP32-C3 SuperMini.
   - Cắt 1 đoạn 4 chân cái cho HX711.
   - Hàn các hàng rào cái này lên mặt trên board đục lỗ 7x9 cm. Khi lắp, chỉ cần cắm ESP32 và HX711 vào socket. Cần nạp lại code hay kiểm tra thì rút ra cực kỳ nhẹ nhàng!
2. **Bố trí mặt trên Board lỗ:**
   - Góc trái trên: Socket cắm ESP32-C3 SuperMini.
   - Góc phải trên: Socket cắm HX711.
   - Góc dưới: Mạch sạc TP4056 + Còi Buzzer hàn sát board.
   - Các trạm cọc cắm ra ngoài (Connector): Hàn hàng rào cắm đực để cắm dây bẹ nối ra màn hình OLED, TFT và Encoder ở mặt trước hộp.
3. **Đi dây mặt sau:**
   - Đường nguồn **VCC (3.3V và 5V)** và **GND**: Kéo bằng dây đồng bọc gen hoặc đắp thiếc liền mạch tạo thành 2 thanh ray nguồn chính chạy dọc mép board.
   - Đường tín hiệu: Dùng dây điện mềm nhiều màu cắt vừa độ dài, tuốt 2 đầu, hàn gọn gàng, không để dây chùng.
   - Sau khi hàn xong, dùng súng bắn keo nến phủ nhẹ lên các mối hàn chịu lực để chống rung gãy.

---

## 4. BỐ TRÍ MẶT TRƯỚC HỘP CÂN (DUAL-SCREEN FRONT PANEL)

Mặt trước của hộp cân được khoét 3 vị trí cực kỳ trực quan và tiện dụng:

```
+---------------------------------------------------------------+
|                      MẶT TRƯỚC HỘP CÂN                        |
|                                                               |
|   +--------------------+          +-----------------------+   |
|   |   OLED 0.96 INCH   |          |    TFT 2.8 INCH       |   |
|   |  (Dành cho người   |          |  (Dành cho khách hàng |   |
|   |       bán)         |          |    quét mã VietQR)    |   |
|   |                    |          |                       |   |
|   | [01] Tao Envy      |          |     +-----------+     |   |
|   | KL:  0.425 kg      |          |     |  [VIETQR] |     |   |
|   | Tien: 25.500 d     |          |     +-----------+     |   |
|   +--------------------+          |                       |   |
|                                   |  TONG TIEN: 25.500 d  |   |
|          ( O )                    |  Quet ma de tra tien  |   |
|     [NÚM XOAY + OK]               +-----------------------+   |
|   (Vặn chọn - Ấn chốt)                                        |
+---------------------------------------------------------------+
```

- **Quy trình vận hành 3 bước:**
  1. Người bán đặt túi hoa quả / thực phẩm lên đĩa cân.
  2. Vặn núm xoay bên trái: Màn hình OLED cuộn qua các mặt hàng, hiển thị đơn giá và số tiền tạm tính tức thời tương ứng với cân nặng.
  3. Ấn thẳng vào núm xoay "OK": Còi kêu "BÍP!", màn hình TFT bên phải lập tức hiện mã **VietQR động** to rõ kèm đúng số tiền. Khách hàng giơ điện thoại quét trong 1 giây là hoàn tất!
