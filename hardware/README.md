# Phần cứng NODO

Nguyên mẫu của nhóm sử dụng một ESP32 tích hợp DHT11, LDR, MQ-2 và các đầu ra quạt, đèn, còi. Một node được nhận vào một nhà/phòng; các số đo thuộc cùng node.

## Sơ đồ kết nối

![Sơ đồ kết nối ESP32 và các cảm biến, cơ cấu chấp hành](../firmware/image/wiring.png)

Sơ đồ do nhóm cung cấp, được lấy từ bản báo cáo nộp. Nhãn trên hình ghi DHT11, hình minh họa linh kiện có chữ DHT22; firmware đang cấu hình DHT11. Chọn đúng DHTTYPE theo cảm biến thực dùng.

## Mô hình sau tháo lắp

![Mô hình phần cứng NODO sau tháo lắp, ảnh đã xử lý nền](../firmware/image/nodo-prototype-white.png)

Ảnh do nhóm cung cấp, đã xử lý nền bằng AI để minh họa trong tài liệu. Đây là ảnh sau tháo lắp; không dùng ảnh đã xử lý thay cho video thực nghiệm hay kiểm tra đường nối chi tiết. Xem [thông tin ảnh](../firmware/image/README.md).

## GPIO và nạp firmware

Xem [PINOUT.md](PINOUT.md) và [hướng dẫn build/nạp](../firmware/README.md). Giữ GPIO, cực kích relay và ngưỡng tương ứng với mạch đang sử dụng. Nối GND chung và kiểm tra điện áp AO/nguồn của từng module trước nạp.

Danh sách thành phần: ESP32, DHT11, module LDR, MQ-2, relay quạt/đèn, quạt, đèn, còi, breadboard, dây jumper và nguồn USB. BOM theo model/số lượng/chi phí thực mua có thể bổ sung tại BOM.csv; chưa có bảng giá xác nhận trong repo.
