# BÁO CÁO TÓM TẮT THIẾT KẾ ĐỒ ÁN MÔN HỌC KỸ THUẬT VI XỬ LÝ

**ĐỀ TÀI:** THIẾT KẾ HỆ THỐNG CÂN TÍNH TIỀN BÁN LẺ THÔNG MINH TÍCH HỢP THANH TOÁN ĐỘNG VIETQR (SMART RETAIL POS SCALE)  
**GIẢNG VIÊN HƯỚNG DẪN:** THẦY VIỆT  
**NHÓM THỰC HIỆN:** NHÓM POSEIDON (5 THÀNH VIÊN)  
- Lê Nguyễn Trường Giang  
- Ngô Quang Thế  
- Lê Anh Khoa  
- Võ Hoàng Anh Vin  
- Phan Văn Đức Hiếu  

---

## 1. TÍNH CẤP THIẾT & Ý NGHĨA THỰC TIỄN CỦA ĐỀ TÀI

Tại các sạp bán lẻ truyền thống, siêu thị mini hay chợ truyền thống ở Việt Nam hiện nay:
- Tiểu thương thường dùng cân đồng hồ cơ hoặc cân điện tử đời cũ, sau đó phải dùng máy tính cầm tay để nhân giá tiền thủ công $\rightarrow$ dễ sai sót, mất thời gian.
- Khi khách thanh toán qua chuyển khoản ngân hàng: Khách phải tự nhập số tài khoản, chọn ngân hàng, gõ đúng từng số tiền lẻ $\rightarrow$ gây ùn ứ hàng dài, dễ chuyển nhầm số tiền hoặc gian lận ảnh chụp màn hình giả mạo.

**Giải pháp của nhóm Poseidon:**
Chế tạo thiết bị **Cân Tính Tiền POS Thông Minh** kết hợp công nghệ vi xử lý **ESP32-C3** với chuẩn thanh toán quốc gia **VietQR (EMVCo)**:
1. Tự động tính tiền chuẩn xác theo thời gian thực dựa trên khối lượng thực tế và danh mục mặt hàng.
2. Tự động sinh mã VietQR động trực tiếp trên thiết bị (Offline 100% không phụ thuộc Internet) mang theo đầy đủ số tài khoản, số tiền chính xác từng đồng và mã hóa đơn.
3. Thiết kế hiển thị 2 màn hình kép: Màn hình OLED phục vụ người bán thao tác nhanh, màn hình TFT màu 2.8 inch hướng về khách hàng hiển thị QR thanh toán chuyên nghiệp.

---

## 2. KIẾN TRÚC PHẦN CỨNG & NGUYÊN LÝ HOẠT ĐỘNG

### 2.1 Sơ đồ khối hệ thống (Block Diagram)

```
[Loadcell 5kg] ---> [ADC 24-bit HX711] 
                             |
                             v (GPIO 0, 1)
[Rotary Encoder KY-040] ---> [ESP32-C3 SUPERMINI] ---> [OLED 0.96" I2C] (Người bán)
 (Núm xoay + Nút OK)         (RISC-V 160MHz)      ---> [TFT 2.8" SPI]  (VietQR Khách)
                             |                    ---> [Buzzer & LED]  (Phản hồi âm thanh)
[Pin 18650 + TP4056] --------+
```

### 2.2 Các khối chức năng chính:
- **Khối Vi điều khiển trung tâm:** Sử dụng vi điều khiển kiến trúc RISC-V 32-bit tốc độ cao 160MHz, xử lý thuật toán lọc số tín hiệu cân nặng và sinh mã QR ma trận phức tạp trong thời gian dưới 50ms.
- **Khối Thu thập trọng lượng (Weight Acquisition):** Cảm biến biến dạng Strain Gauge (Loadcell) nối cầu Wheatstone đi qua bộ biến đổi tương tự - số ADC 24-bit chuyên dụng HX711 với độ phân giải siêu cao (đạt độ chính xác $\pm 1\text{g}$).
- **Khối Hiển thị kép (Dual-Display System):**
  - Màn hình OLED 0.96 inch giao tiếp I2C hiển thị tốc độ cao (10-20Hz) không bị trễ/nháy.
  - Màn hình TFT 2.8 inch chuẩn màu ST7789 giao tiếp SPI tốc độ cao hiển thị mã QR kích thước lớn $200 \times 200\text{ px}$.
- **Khối Nguồn thông minh:** Tích hợp pin sạc Lithium 18650 dung lượng 2200mAh kèm module quản lý sạc Type-C TP4056, cho phép cân vận hành liên tục 8-12 tiếng độc lập không cần cắm điện lưới.

---

## 3. THUẬT TOÁN & PHẦN MỀM ĐỘC ĐÁO

### 3.1 Thuật toán sinh VietQR EMVCo Offline (Điểm nhấn học thuật):
Hệ thống không cần kết nối API của bất kỳ bên thứ 3 nào mà tự sinh chuỗi TLV (Tag-Length-Value) chuẩn EMVCo quốc tế:
- Tag 00: Phiên bản định dạng (`01`).
- Tag 01: Phương thức khởi tạo (`12` - Dynamic QR).
- Tag 38: Thông tin định danh NAPAS ngân hàng (Mã BIN ngân hàng + Số tài khoản thụ hưởng).
- Tag 54: Số tiền chính xác tính từ $Weight \times Price$.
- Tag 62: Mã hóa đơn / nội dung đơn hàng.
- Tag 63: Mã kiểm dư vòng **CRC16-CCITT** (Đa thức $0\text{x}1021$, Khởi tạo $0\text{xFFFF}$).

### 3.2 Bộ lọc trung vị (Median Filter) chống rung bàn cân:
Để loại bỏ hiện tượng nhảy số khi đặt hàng hóa lên đĩa cân, vi điều khiển lấy 5 mẫu liên tiếp từ HX711, sắp xếp loại bỏ giá trị cực trị lớn nhất/nhỏ nhất và tính trung bình trọng số, đảm bảo số cân đứng yên vững chắc.

---

## 4. KẾT QUẢ ĐẠT ĐƯỢC & TÍNH KHẢ THI
- Thiết bị nhỏ gọn, đóng gói chắc chắn trên board phíp đồng đục lỗ (Perfboard), loại bỏ hoàn toàn dây cắm breadboard lỏng lẻo.
- Tổng chi phí hoàn thiện dưới 360.000 VNĐ, cực kỳ tiết kiệm cho sinh viên nhưng mang tính ứng dụng thực tế cao.
- Đáp ứng trọn vẹn yêu cầu khắt khe của môn học Kỹ thuật Vi xử lý: Giao tiếp cảm biến chuyên dụng (ADC 24-bit), chuẩn bus I2C, chuẩn bus SPI, ngắt ngoài phần cứng (External Interrupts cho Encoder), thuật toán xử lý tín hiệu và định dạng dữ liệu viễn thông (EMVCo VietQR).
