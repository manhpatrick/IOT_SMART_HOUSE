# Điều khiển từ xa và quy tắc tự động

Operator gửi lệnh khi node active/online, broker kết nối và không có lệnh pending. Admin giám sát, quản lý lifecycle và cấu hình ngưỡng. Bảo vệ gas/nhiệt ưu tiên các yêu cầu tắt đầu ra có xung đột.

## Backend và simulator

Envelope có automaticEnabled=true; lệnh user/voice thêm manualOverrideSeconds=300 và safetyPriority=true. Backend lưu lease sau ACK. Simulator giữ đầu ra tối đa 300 giây, sau đó quay về ngưỡng tự động; cảnh báo nhiệt/gas luôn ưu tiên. expiresAt là hạn tiếp nhận lệnh, không phải thời hạn giữ đầu ra.

## Firmware nhóm bàn giao

Sketch tại firmware/esp32_sensor/esp32_sensor.ino giữ đầu ra manual không giới hạn thời gian cho tới khi người dùng gửi lệnh khác hoặc lưu lại cấu hình AUTO. Sketch không đọc trường manualOverrideSeconds. Khi mode=AUTO, các đầu ra không bị khóa chạy theo hysteresis; nhiệt/gas có thể ghi đè đầu ra khi cảnh báo.

Để demo trở lại tự động sau lệnh tay, lưu cấu hình AUTO trên web. Cần phân biệt hành vi sketch này với lease 300 giây trong simulator; xem [đối chiếu firmware](../firmware/REVIEW.md). Mã bàn giao đã được giữ nguyên trong lần đồng bộ.
