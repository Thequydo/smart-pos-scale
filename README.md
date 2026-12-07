# DỰ ÁN: CÂN TÍNH TIỀN BÁN LẺ THÔNG MINH TÍCH HỢP VIETQR (SMART POS SCALE)

**Môn học:** Kỹ thuật Vi xử lý / Hệ thống nhúng (ĐHBK - ĐHĐN)  
**Giảng viên hướng dẫn:** Thầy Việt  
**Nhóm thực hiện:** **POSEIDON** (5 thành viên)
- Lê Nguyễn Trường Giang
- Ngô Quang Thế
- Lê Anh Khoa
- Võ Hoàng Anh Vin
- Phan Văn Đức Hiếu

---

## MỤC LỤC TÀI LIỆU TRONG GÓI DỰ ÁN

| Thư mục / Tệp tin | Nội dung & Công dụng |
| :--- | :--- |
| **`esp_idf_firmware/`** | **Mã nguồn chính (ESP-IDF C thuần)** cho ESP32-C3 SuperMini (gồm `main.c`, `config.h`, `vietqr.c`, `qrcode.c`, `hx711.c`, `ssd1306.c`, `st7789.c`) |
| **`Shopping_List_VietDuc.md`** | Danh sách linh kiện & vật tư hàn mạch chuẩn tên tại **Điện Tử Việt Đức (698 Tôn Đức Thắng)** |
| **`Hardware_Guide.md`** | Sơ đồ đấu chân GPIO chi tiết, hướng dẫn hàn board lỗ (Perfboard) & lắp cơ khí Loadcell 5kg |
| **`Huong_Dan_Build_ESP_IDF.md`** | Hướng dẫn cài đặt, biên dịch (`idf.py build`) và nạp firmware vào ESP32-C3 |
| **`BaoCao_ThuyetTrinh.md`** | Đề cương báo cáo đồ án & nội dung thuyết trình bảo vệ trước giảng viên |
| `smart_pos_scale.ino`, `config.h`, `VietQR.h` | Mã nguồn tham khảo bản Arduino C++ (dùng test nhanh nếu cần) |

---

## QUY TRÌNH THỰC HIỆN NHANH CHO NHÓM (4 BƯỚC)

1. **Mua linh kiện:** Dùng file `Shopping_List_VietDuc.md` đi mua 1 lượt tại Điện Tử Việt Đức (~350k).
2. **Hàn board lỗ & Đấu nối:** Làm theo sơ đồ chân trong `Hardware_Guide.md` (nhớ hàn **lược cái vuông đơn 1x40P** làm socket cắm cho ESP32-C3 và HX711).
3. **Cấu hình & Nạp code:**
   - Mở `esp_idf_firmware/main/config.h` điền **Mã BIN ngân hàng** và **Số tài khoản** nhận tiền của nhóm.
   - Build và flash theo `Huong_Dan_Build_ESP_IDF.md` (`idf.py set-target esp32c3`, `idf.py build`, `idf.py -p COMx flash monitor`).
4. **Hoàn thiện khung & Báo cáo:** Làm hộp mô hình kích thước chuẩn (`~20 × 16 × 13 cm`), hiệu chuẩn hệ số `LOADCELL_CALIBRATION_FACTOR`, hoàn thiện slide dựa trên `BaoCao_ThuyetTrinh.md`.


## Chạy bản GitHub

- ESP-IDF đọc thiết lập riêng từ `esp_idf_firmware/main/local_config.h`. Sao chép `local_config.example.h` rồi điền Wi-Fi và thông tin thanh toán trước khi dùng thật. Bản Arduino đọc `local_config.h` ở thư mục chứa sketch.
- Nếu cần ảnh QR riêng trên màn chào TFT, đặt file `qr_image.h` vào `esp_idf_firmware/main`.
- Mở `poseidon-dashboard/index.html` để xem giao diện với dữ liệu mẫu. Firmware nhúng giao diện trong `esp_idf_firmware/main/web_server.c`.
