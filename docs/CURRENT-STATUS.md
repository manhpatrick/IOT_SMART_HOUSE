# Trạng thái hệ thống NODO

Cập nhật 02/12/2026. Nhóm xác nhận phần cứng đã ghép với hệ thống và demo hoàn tất. Firmware bàn giao đã lưu tại [firmware/](../firmware/README.md), thay cho sketch nền cũ.

## Bộ nộp

- [Báo cáo Word](../Bao_cao_IOT.docx) nằm ở thư mục gốc.
- [Sơ đồ nối dây và ảnh mô hình](../firmware/image/README.md).
- [Firmware và cấu hình mẫu](../firmware/README.md); [GPIO](../hardware/PINOUT.md).
- [Kịch bản demo](EXAM-GUIDE.md), [kế hoạch kiểm thử](TEST-PLAN.md), [mẫu ghi kết quả](DEMO-RESULTS-TEMPLATE.csv).
- [Kết quả kiểm tra phần mềm](VALIDATION.md), [log 56/56 ca đạt ngày 30/11](experiments/software-tests-20261130.txt).

## Phạm vi vận hành

Một ESP32 climate thu cả nhiệt độ, độ ẩm, ánh sáng và gas, điều khiển quạt/đèn/còi. Một node thuộc một nhà/phòng. Admin quản lý tài khoản, bàn giao và vòng đời; operator nhận node bằng mã claim, quản lý nhà/phòng và mời viewer; viewer xem nhà được chia sẻ.

Web desktop tại / cho admin và /app cho operator/viewer. Trang điều khiển và voice tách khỏi cấu hình ngưỡng. AI cảm biến dùng Elman RNN; đăng nhập dùng circular KDE. Docker chạy phần mềm, broker lab chạy riêng và firmware chạy trên ESP32.

## Bản firmware hiện tại

Mã giữ nguyên từ file nhóm gửi ngày 02/12. Cấu hình mẫu dùng smartroom/{id}/telemetry, status, command, config, ack. Xem [đối chiếu hành vi](../firmware/REVIEW.md): manual khóa tới khi có lệnh khác/lưu AUTO, khác lease 300 giây của simulator; vòng chờ reconnect tạm dừng đọc cảm biến.

## Chạy lại

1. Clone repo; cài Node.js 24+ và npm ci.
2. Docker Desktop và broker Mosquitto lab chạy; điền .env.mqtt-lab từ mẫu bằng tài khoản MQTT backend.
3. Chạy npm run docker:mqtt; mở http://127.0.0.1:3080.
4. Firmware dùng IP LAN broker, credential của node, đúng device ID/clientId/topic. Không dùng localhost hoặc host.docker.internal trên ESP32.

Ngưỡng gas là ADC raw, ánh sáng là phần trăm tương đối. Kết quả AI định lượng đang dùng dữ liệu mô phỏng có nhãn. HTTPS/TLS công khai, OTA, buffer offline, xoay credential tự động và mở rộng nhiều replica là các hướng phát triển.
