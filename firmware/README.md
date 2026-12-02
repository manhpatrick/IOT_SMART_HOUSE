# Firmware ESP32 — NODO

Bản firmware nhóm bàn giao ngày 02/12/2026, sử dụng cho mô hình đã ghép và demo: một ESP32 đọc DHT11, LDR, MQ-2 và điều khiển quạt, đèn, còi. Mã nguồn tại [esp32_sensor/esp32_sensor.ino](esp32_sensor/esp32_sensor.ino) được giữ nguyên từ file nhóm gửi.

## Sơ đồ và mô hình

![Sơ đồ nối dây](image/wiring.png)

![Mô hình sau tháo lắp, ảnh đã xử lý nền](image/nodo-prototype-white.png)

Ảnh và chú thích tại [image/](image/README.md); GPIO tại [hardware/PINOUT](../hardware/PINOUT.md).

## Cài đặt và nạp

1. Mở esp32_sensor/esp32_sensor.ino bằng Arduino IDE, chọn board ESP32 phù hợp, ví dụ ESP32 Dev Module.
2. Cấu hình đã compile thành công: Espressif Arduino core 2.0.17 (PlatformIO espressif32 6.9.0), PubSubClient 2.8, ArduinoJson 6.21.5, DHT sensor library 1.4.6, Adafruit Unified Sensor 1.1.15. WiFi, Preferences và time đi kèm core ESP32.
3. Copy secrets.example.h thành secrets.h. Điền Wi-Fi, IP LAN broker, port, DEVICE_ID và DEVICE_TOKEN được admin cấp. Khi đổi NODO_DEVICE_ID, cả năm topic trong file mẫu đổi theo.
4. Nạp board, mở Serial Monitor 115200 baud. Dừng MQTTX dùng cùng clientId để tránh hai client ngắt kết nối lẫn nhau.

```text
smartroom/{DEVICE_ID}/telemetry
smartroom/{DEVICE_ID}/status
smartroom/{DEVICE_ID}/command
smartroom/{DEVICE_ID}/config
smartroom/{DEVICE_ID}/ack
```

Username = clientId = DEVICE_ID. DEVICE_TOKEN là mật khẩu MQTT của node; khác tài khoản web, tài khoản backend và mã nhận thiết bị. Không commit secrets.h; file local có sẵn được giữ nguyên, khi đổi từ bản cũ cần bổ sung TOPIC_ACK và kiểm tra toàn bộ topic theo mẫu mới.

## Kiểm tra build

Compile ngày 02/12/2026 với ESP32 Dev Module và secrets mẫu: PASS. RAM 46.480/327.680 byte (14,2%), flash 795.005/1.310.720 byte (60,7%). Không nạp hoặc thay firmware trên board trong lượt đồng bộ Git này. [Log build](../docs/experiments/firmware-build-20261202.txt).

## Hành vi của bản bàn giao

- DHT, LDR và MQ-2 được đọc mỗi 2 giây; telemetry định kỳ 5 giây và ngay sau kết nối/lệnh/cấu hình.
- Telemetry gồm deviceId, bootId, seq, timestamp UTC, readings.temperature/humidity/lightPercent/gasRaw và state.fan/light/buzzer/mode.
- NTP đồng bộ giờ; NVS giữ mode và các ngưỡng qua reset.
- Status online/firmware/fault gửi lúc kết nối; LWT báo mất kết nối. Telemetry định kỳ cũng cập nhật last_seen ở backend.
- Nhận envelope kind/payload/commandId cho config và actuator; phản hồi ACK applied/failed với trạng thái đầu ra.
- Quạt, đèn và gas dùng ngưỡng bật/tắt có hysteresis; nhiệt/gas được ưu tiên khi yêu cầu tắt quạt/còi xung đột cảnh báo.
- Lệnh tay khóa đầu ra **không giới hạn thời gian** cho tới khi có lệnh khác hoặc lưu lại cấu hình AUTO. Bản này không thực thi manualOverrideSeconds=300 của simulator/backend.
- Wi-Fi/MQTT reconnect dùng vòng chờ. PubSubClient publish QoS 0, subscribe command/config QoS 1 và đăng ký LWT QoS 1.

Xem [REVIEW.md](REVIEW.md) để đối chiếu các khác biệt giữa sketch bàn giao và hợp đồng backend. MQ-2 là ADC raw 0–4095; LDR là phần trăm tương đối. Ngưỡng mặc định cần phù hợp với số nền của mạch.
