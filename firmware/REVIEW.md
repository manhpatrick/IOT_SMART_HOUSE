# Đối chiếu bản firmware bàn giao — 02/12/2026

Nhóm xác nhận đã ghép và demo mô hình. File esp32_sensor (1).ino được đưa vào esp32_sensor/esp32_sensor.ino, giữ nguyên logic; secrets.example.h được đồng bộ với năm topic smartroom của backend.

| Chức năng | Bản bàn giao |
| --- | --- |
| Cảm biến / đầu ra | DHT11, LDR, MQ-2; quạt, đèn, còi |
| Telemetry | deviceId, bootId, seq, timestamp, readings và state |
| Trạng thái | online, firmware, fault; LWT khi mất kết nối |
| Điều khiển / cấu hình | Envelope kind, payload, commandId; ACK applied hoặc failed |
| Ngưỡng | Hysteresis cho quạt, ánh sáng và gas; lưu mode/ngưỡng trong NVS |
| Bảo vệ | Ưu tiên nhiệt độ/gas, chặn yêu cầu tắt còi/quạt khi xung đột cảnh báo |

## Khác biệt cần biết khi vận hành

Đây là mô tả mã thực tế, không phải trạng thái chờ bàn giao:

- Manual khóa vô thời hạn; lưu cấu hình AUTO để nhả khóa. Backend/simulator dùng thời hạn 300 giây; sketch không đọc manualOverrideSeconds, automaticEnabled hoặc safetyPriority.
- Sketch không đối chiếu deviceId/expiresAt hoặc lưu commandId đã xử lý; việc chặn lệnh trùng/quá hạn ở thiết bị là hướng cải tiến. Backend vẫn kiểm tra ACK đúng node và thời hạn khi tiếp nhận.
- Mất Wi-Fi/MQTT dẫn tới vòng chờ reconnect, tạm dừng vòng đọc cảm biến. Không có buffer telemetry offline hoặc OTA.
- NTP thất bại trả timestamp cố định 2026-11-15T08:00:00Z; backend có thể từ chối bản tin ngoài cửa sổ thời gian. Cần đồng bộ NTP để vận hành đúng.
- DHT lỗi giữ số đo gần nhất (hoặc giá trị khởi tạo), fault được gửi trong status khi kết nối; telemetry vẫn dùng thời gian gửi. Không diễn giải số đo này như kết quả đo mới khi DHT lỗi.
- Status không có timer heartbeat riêng; backend cập nhật last_seen từ telemetry 5 giây. PubSubClient publish QoS 0.
- Payload actuator ngoài fan/light/buzzer hiện vẫn có thể nhận ACK applied dù không đổi đầu ra; chỉ gửi actuator hợp lệ từ backend.

Mã nguồn được giữ đúng bản nhóm gửi; các khác biệt này không bị sửa ngầm khi đóng gói. Cấu hình mạng và credential thật nằm ngoài Git trong secrets.h.
