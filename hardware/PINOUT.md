# Phân bổ GPIO của mô hình NODO

Theo firmware nhóm bàn giao ngày 02/12/2026. Sơ đồ và ảnh tại [firmware/image](../firmware/image/README.md).

| Thành phần | GPIO | Cách dùng trong sketch |
| --- | --- | --- |
| DHT11 | 16 | Nhiệt độ và độ ẩm, đọc mỗi 2 giây |
| MQ-2 | 34 | analogRead, gasRaw 0–4095 |
| LDR | 35 | map ADC 0–4095 thành phần trăm 100–0 |
| Buzzer | 18 | HIGH bật, LOW tắt |
| LED / đèn | 19 | HIGH bật, LOW tắt |
| Relay / quạt | 23 | Relay active-HIGH: HIGH bật, LOW tắt |

Giữ GND chung, kiểm tra điện áp AO/nguồn và cực kích relay phù hợp board. Gas là ADC raw, ánh sáng là phần trăm tương đối; không phải ppm/lux đã hiệu chuẩn. Nhãn linh kiện trên sơ đồ ghi DHT11 trong khi ảnh minh họa có chữ DHT22; DHTTYPE của sketch là DHT11.
