# MQTT contract — ESP32 ↔ Backend

**Chính sách điều khiển mới:** bật/tắt từ xa và tự động cùng hoạt động, không chọn mode loại trừ. Envelope thêm automaticEnabled=true; lệnh actuator tay có manualOverrideSeconds=300 và safetyPriority=true. Cảnh báo ưu tiên, sau lease quay về ngưỡng tự động. Trường mode trong ví dụ cũ là dữ liệu tương thích, không dùng để ngừng rule local. Firmware cần cập nhật theo [HYBRID-CONTROL](HYBRID-CONTROL.md); sketch legacy chưa triển khai.

Phạm vi vật lý của nhóm: **một ESP32**. Profile `climate` nhận chung DHT (nhiệt độ/độ ẩm), LDR (ánh sáng) và MQ-2 (gas), điều khiển quạt/còi/đèn. Profile `lighting` riêng chỉ LDR/LED vẫn giữ để tương thích. Các ví dụ node-01/node-02 minh họa loại node, không bắt buộc hai board. Node ghép MQTTX hiện dùng `hw-climate-01`, profile climate. Chi tiết [một node đa cảm biến](ONE-NODE-MULTISENSOR.md).

Firmware nhóm cung cấp có cả DHT11/MQ-2/LDR/LED/quạt/còi trên một board. BE/FE đã nhận đủ nhóm cảm biến trên climate; firmware còn dùng giao thức cũ và phải sửa transport/ACK trước khi ghép. Xem [review firmware](../firmware/REVIEW.md). Không có cửa hoặc servo trong phạm vi này.

## Topic

Prefix mặc định `smartroom` (một cấp, không chứa `/`). Thay `{deviceId}` bằng `node-01`, `node-02` hoặc ID đã đăng ký.

| Topic | Bên gửi | QoS đề xuất | Retain |
| --- | --- | --- | --- |
| `smartroom/{deviceId}/telemetry` | ESP32 | 0 hoặc 1 | false |
| `smartroom/{deviceId}/status` | ESP32/LWT | 1 | true |
| `smartroom/{deviceId}/command` | BE | 1 | false |
| `smartroom/{deviceId}/config` | BE | 1 | false |
| `smartroom/{deviceId}/ack` | ESP32 | 1 | false |

ESP32 chỉ publish telemetry/status/ack của chính mình; chỉ subscribe command/config của chính mình. Backend dùng tài khoản riêng để đọc các node và gửi lệnh. QoS 1 cần thư viện firmware hỗ trợ publish QoS 1; đừng mặc định mọi thư viện MQTT Arduino đều hỗ trợ.

## Telemetry climate

```json
{
  "deviceId": "node-01",
  "bootId": "random-id-for-this-boot",
  "seq": 1,
  "timestamp": "2026-11-06T08:00:00.000Z",
  "readings": { "temperature": 29.2, "humidity": 65.1, "lightPercent": 28, "gasRaw": 650 },
  "state": { "fan": false, "buzzer": false, "light": true, "mode": "AUTO" }
}
```

`temperature`: °C, [-40,80]. `humidity`: %RH, [0,100]. Climate phải có cả hai trường. Không gửi giá trị đọc lỗi như NaN hoặc số giả; gửi trạng thái lỗi và thử đọc lại.

Climate nhận thêm `readings.gasRaw` tùy chọn: số nguyên ADC 0–4095. Backend lưu gas_raw, cảnh báo gas và tự gửi lệnh buzzer có ACK; cấu hình thêm gasThreshold/gasClearThreshold. Chi tiết giao thức, hysteresis và thử MQTTX tại [GAS-ALARM](GAS-ALARM.md). Không gửi MQ-2 raw dưới dạng ppm và không gửi giá trị 0 thay cho cảm biến lỗi.

Climate cũng nhận `readings.lightPercent` tùy chọn [0,100], lớn hơn là sáng hơn; state có `light`. Board ba cảm biến gửi đủ bốn chỉ số trong cùng readings. Trường tùy chọn giúp tương thích payload DHT cũ; thiếu ánh sáng/gas không được diễn giải là 0 hoặc mới. Một node dùng chung house/room cho tất cả cảm biến.

## Telemetry lighting

```json
{
  "deviceId": "node-02",
  "bootId": "random-id-for-this-boot",
  "seq": 1,
  "timestamp": "2026-11-06T08:00:00.000Z",
  "readings": { "lightPercent": 28 },
  "state": { "light": true, "mode": "AUTO" }
}
```

`lightPercent`: độ sáng tương đối [0,100], quy ước số lớn = sáng hơn. Hai bạn firmware tự map giá trị ADC theo mạch LDR, không gọi đây là lux khi chưa hiệu chuẩn. Lighting bắt buộc có lightPercent.

Chu kỳ gợi ý 4 giây, `seq` tăng cho mỗi bản tin; `bootId` đổi mỗi lần khởi động. Timestamp UTC ISO 8601, đồng bộ NTP; BE cho phép tối đa 7 ngày trước và 2 phút tương lai. Bộ ba deviceId/bootId/seq chống duplicate. Chu kỳ đọc phải phù hợp cảm biến thực tế.

## Heartbeat/LWT

ESP32 thiết lập LWT trước CONNECT:

```json
{ "online": false }
```

Khi kết nối và mỗi 10 giây:

```json
{ "online": true, "firmware": "1.0.0", "fault": null }
```

`fault` có thể là mô tả lỗi ngắn. Gửi null chỉ khi đã kiểm tra không còn lỗi; heartbeat không có trường fault giữ lỗi cũ, không tự xóa fault chỉ vì đã gửi được bản tin. Khi ngắt có chủ đích, publish offline trước DISCONNECT vì LWT chủ yếu dành cho ngắt bất thường. Ngưỡng offline mặc định 35 giây, có thể chỉnh từ admin. Broker LWT có thể đến sau tùy keepalive; heartbeat timeout vẫn giúp BE phát hiện.

## Lệnh điều khiển

BE publish không retained:

```json
{
  "commandId": "uuid",
  "deviceId": "node-01",
  "kind": "actuator",
  "payload": { "actuator": "fan", "value": true },
  "timestamp": "2026-11-06T08:00:00.000Z",
  "expiresAt": "2026-11-06T08:00:15.000Z"
}
```

Các actuator: climate = `fan`, `buzzer`, `light`; lighting = `light`. Điều khiển trực tiếp cùng hoạt động với rule tự động, không yêu cầu chọn `MANUAL`. Dùng lệnh đặt trạng thái cụ thể `true/false` để dễ idempotent, không dùng lệnh toggle. Lệnh tay có lease theo [HYBRID-CONTROL](HYBRID-CONTROL.md); khi gas còn cảnh báo không cho tắt còi thủ công.

## Cấu hình

```json
{
  "commandId": "uuid",
  "deviceId": "node-01",
  "kind": "config",
  "payload": { "mode": "AUTO", "fanOn": 30, "fanOff": 28, "temperatureAlert": 35, "lightOn": 30, "lightOff": 45, "gasThreshold": 1200, "gasClearThreshold": 1000 },
  "timestamp": "2026-11-06T08:00:00.000Z",
  "expiresAt": "2026-11-06T08:00:15.000Z"
}
```

Lighting payload: `{ "mode": "AUTO", "lightOn": 30, "lightOff": 45 }`.

- Climate AUTO: nhiệt độ ≥ fanOn thì bật quạt; ≤ fanOff thì tắt; giữa hai ngưỡng giữ trạng thái. Đèn bật khi lightPercent ≤ lightOn, tắt khi ≥ lightOff. Phối hợp còi nhiệt/gas theo GAS-ALARM; gas ưu tiên cả Manual/Auto.
- Lighting AUTO: sáng ≤ lightOn thì bật LED; ≥ lightOff thì tắt; giữa hai ngưỡng giữ trạng thái.
- `mode` trong các ví dụ là trường tương thích dữ liệu cũ; với automaticEnabled=true không được dùng MANUAL để ngừng rule/bảo vệ. Giữ đầu ra theo lease của lệnh tay rồi quay về tự động như HYBRID-CONTROL.
- Lưu cấu hình vào NVS nếu cần giữ qua lần reset; vẫn chạy Auto khi mất server.

## ACK

ESP32 gửi sau khi thực thi:

```json
{
  "commandId": "uuid",
  "status": "applied",
  "message": "Applied output state",
  "state": { "fan": true, "buzzer": false, "mode": "MANUAL" }
}
```

Nếu lỗi: `status: "failed"`, thêm message. Thiếu commandId hoặc ACK sai topic sẽ không xác nhận được lệnh. ACK trùng không áp dụng lại. ACK mới phải được BE nhận trước expiresAt; ACK đúng hạn đã ghi bền vững có thể được đối soát sau đó nếu DB tạm lỗi. Chỉ đánh dấu applied sau khi lưu được config/trạng thái tương ứng.

Firmware cần kiểm tra expiresAt và deviceId, bỏ lệnh hết hạn, ghi nhớ các commandId gần nhất và gửi lại ACK cũ khi nhận trùng. MQTT PUBACK không thay thế application ACK. Backend hiện không tự retry lệnh; người dùng có thể gửi lại sau timeout với commandId mới.

## Kiểm thử ghép phần cứng

Quy trình cài broker, bàn giao credential và ghép từng bước: [HARDWARE-INTEGRATION.md](HARDWARE-INTEGRATION.md). Các ca có thao tác/expected/minh chứng: [TEST-PLAN.md](TEST-PLAN.md), luồng thi mới tại [EXAM-GUIDE](EXAM-GUIDE.md). Tạo gói mẫu có timestamp hiện tại bằng `node backend/scripts/mqtt-sample.js hw-climate-01 climate`; không copy nguyên timestamp minh họa cũ khi thử.

1. Đọc dữ liệu thật → publish → BE lưu → web cập nhật.
2. Đổi ngưỡng → ACK → DB và UI cập nhật; kiểm tra lệnh tay cùng rule tự động theo lease, không chọn mode loại trừ.
3. Bật/tắt đầu ra → ACK → xác nhận chân đầu ra bằng mô hình thực tế.
4. Tắt Wi-Fi → offline/cảnh báo; khôi phục → tự reconnect và đăng ký lại topic.
5. Publish topic của node khác → broker từ chối; không chỉ kiểm tra BE bỏ bản tin.
6. Admin khóa node → broker ngắt phiên và từ chối CONNECT lại.
7. Gửi duplicate/invalid/late payload, ACK trễ và lệnh trùng.

Adapter hiện dùng topic control của Mosquitto Dynamic Security. Thiết lập broker/TLS/ACL và kiểm thử thực tế là phần bắt buộc trước khi tuyên bố hoàn thiện luồng thiết bị thật. Tham khảo [Mosquitto Dynamic Security](https://mosquitto.org/documentation/dynamic-security/) và [ESP32 Wi-Fi API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html).
