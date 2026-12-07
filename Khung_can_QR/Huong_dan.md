# Khung cân QR in 3D

Thân vỏ in liền một khối, kích thước đáy 200 × 120 mm, cao 75 mm khi đóng nắp. Mặt trước nghiêng khoảng 64° so với bàn, lùi 35 mm từ chân lên mép nắp. LCD1602 nằm trái và TFT ST7789 1,54″ nằm phải trên cùng mặt trước. Hai tâm màn cách nhau 84 mm. Hai cửa sổ cách nhau khoảng 36 mm. Với PCB LCD rộng 80 mm và PCB TFT rộng 44 mm cùng đặt giữa cửa sổ, khoảng cách dự kiến giữa hai mép PCB là 22 mm. Nắp và mặt cân tháo riêng.

| STL | Kích thước bao | Cách dùng |
|---|---|---|
| Base_Frame | 200 × 120 × 72 | Thân liền khối, hai ô hiển thị và lỗ mồi encoder phía trước, đáy mở và rãnh dây phía sau |
| Lid | 200 × 85 × 7 | Nắp dày 3, gờ định vị 4 hướng xuống, lỗ 48 × 36 nhường trụ động |
| Weighing_Platform | 170 × 100 × 6 | Mặt khay có đáy 4 và gờ 2, đặt trên tấm kim loại chịu lực |
| Loadcell_Mount_Template | 48 × 28 × 3 | Phôi lấy dấu khoan. Gá chịu lực thực tế làm bằng kim loại |
| ESP32_Mount | 68 × 35 × 3 | Khay dây rút cho PCB ESP32-C3-DevKitM-1 38,91 × 25,40 |
| HX711_Mount | 52 × 31 × 3 | Khay dây rút cho PCB 22 × 22 hoặc tối đa 35 × 21 |
| Battery_Holder_Tray | 82 × 32 × 3 | Khay dây rút cho đế giữ pin 18650 |
| Charger_Tray | 44 × 26 × 3 | Khay dây rút cho bo sạc TP4056 |

## Cụm chịu lực

Đặt tấm đế thép khoảng 174 × 94 × 5 trên bốn chân thấp bên trong vỏ hở đáy. Bắt đầu cố định của loadcell vào bệ kim loại cứng cố định trên tấm đế. Đầu động nối với trụ kim loại đi xuyên qua nắp và bắt vào tấm nhôm khoảng 160 × 90 × 4 ở mặt dưới khay. Bố trí nẹp hoặc gân kim loại trên cụm tấm đế nếu tấm bị võng khi kiểm tra tải lệch tâm. Đặt chân xa nhau, trên nền phẳng và cứng.

**Đường truyền lực** từ vật cân qua khay, tấm nhôm, trụ động, loadcell, bệ cố định, tấm đế thép, chân đế rồi xuống bàn. Vỏ đứng riêng quanh cụm đế. Có thể giữ vỏ bằng chặn định vị gắn vào phần đế cố định nếu cần vận chuyển. Giữ khoảng hở giữa vỏ và mọi phần chuyển động. Siết vít theo hướng lắp của loadcell và kiểm tra chiều sâu ren để vít không chạm đáy lỗ. Cho dây cảm biến vòng chùng rồi cố định dây về phía đầu cố định.

Mặt cân sâu 100 mm, mép trước nhô 25 mm so với mép nắp. Ưu tiên đặt tải ở giữa bàn cân. Hình lắp đặt mặt dưới tấm nhôm cách nắp 4 mm ở trạng thái chưa tải. Đây là khe hở thiết kế ban đầu. Đo lại khe hở dưới tải, cả khi đặt tải lệch góc, và chỉnh chiều cao trụ nếu tấm nhôm hoặc khay tiến sát nắp. Kiểm tra trụ không chạm miệng lỗ theo mọi hướng. Gắn khay lên tấm nhôm bằng lớp băng dính mỏng hoặc vít ngắn phù hợp. Đặt tải tăng dần sau khi hiệu chuẩn, tính cả khối lượng cụm động trong giới hạn loadcell và kiểm tra số đọc về lại 0 sau khi bỏ tải.

## Lắp điện tử

- **LCD1602.** Lắp từ phía trong thân. Cửa sổ 65,5 × 17, bước lỗ mồi 75 × 31 đo dọc mặt nghiêng. Ướm PCB 80 × 36 vào mặt trong và khoan tròn bốn lỗ mồi theo vít thực tế. Dùng trụ cách điện để chỉnh vị trí kính.
- **TFT ST7789 1,54″.** Lắp ngay bên phải LCD từ trong vỏ, mặt kính hướng ra qua cửa sổ danh nghĩa 30 × 30. Dùng đệm và băng dính hai mặt dán vào viền PCB để ướm vị trí. Kiểm tra vùng hiển thị, kích thước mạch, đầu cắm và độ hở với PCB LCD. Ô TFT là kích thước thử. Sửa QR_VIEW_X, QR_VIEW_Y hoặc bổ sung QR_PILOTS trong nguồn CAD khi có số đo bo.
- **ESP32 và HX711.** Luồn dây rút khe dọc hai cạnh, kê bo bằng trụ hoặc đệm cách điện để mối hàn và chân cắm có chỗ trống. Dùng đệm cách điện khi gắn khay lên đế kim loại. Chừa lối tháo đầu cắm và luồn dây nguồn qua rãnh sau của nắp.
- **Encoder.** Lỗ mồi vuông 5 mm nằm bên phải TFT. Kiểm tra thân encoder và đuôi dây có lọt cạnh bo TFT rồi khoan tròn theo đường kính thực tế của cổ ren, danh nghĩa Ø7 mm theo thông tin đã gửi.
- **Cụm nguồn.** Ướm đế giữ pin 18650 và bo sạc TP4056 lên các khay riêng rồi cố định bằng dây rút và đệm cách điện. Dịch ESP32 về giữa thân để tránh vùng bên dưới TFT. Đo cổng Type-C, độ nhô đầu cắm và loại công tắc trước khi mở lỗ. Điền REAR_POWER_OPENINGS trong nguồn CAD sau khi đo và xác định vị trí. 
- **Loadcell 5 kg.** Trước khi gia công bệ và trụ, đo dài × rộng × cao, tâm các lỗ tính từ từng đầu, bước lỗ, cỡ ren, chiều sâu ren hữu dụng và hướng tải. Các khối kim loại và thanh cảm biến trong hình lắp chỉ minh họa vị trí. Mốc chiều cao và tọa độ của chúng chưa phải bản vẽ gia công.

## Chỉnh CAD và in

Mở Assembly.scad bằng OpenSCAD để xem lắp ráp. Các chi tiết vỏ hiển thị mờ để thấy đường truyền lực. Chọn tên chi tiết ở biến part để xem riêng. Nguồn tham số nằm trong scale_cad.py. Sửa các kích thước và tọa độ lỗ ở đầu file, sau đó chạy `python scale_cad.py` để tạo lại STL và Assembly.scad. STL dùng mm.

Đặt thân lên mặt đáy rộng, hai ô hiển thị hướng ra phía trước. Trong phần mềm cắt lớp, kiểm tra và thêm support ở cạnh trên của hai cửa sổ để in các nhịp ngang. Nắp in với mặt ngoài úp xuống và gờ hướng lên. Thử PETG, lớp 0,2 mm và ít nhất 4 đường thành. Chừa chỗ cho brim trên bàn in. Có thể cắt in thử vùng mặt trước trong slicer để ướm hai màn trước khi in cả thân. Bản in và khả năng chịu tải thực tế chưa được thử trên phần cứng.
