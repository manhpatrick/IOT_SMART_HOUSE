# Kết quả kiểm tra NODO

## Đồng bộ firmware và dọn repository — 02/12/2026

- Sketch khớp nguyên byte với file esp32_sensor (1).ino nhóm gửi; không thay logic điều khiển.
- Build ESP32 Dev Module: PASS với Arduino core 2.0.17, PubSubClient 2.8, ArduinoJson 6.21.5, DHT 1.4.6 và Adafruit Unified Sensor 1.1.15. Dùng secrets mẫu, không dùng mật khẩu local. [Log](experiments/firmware-build-20261202.txt).
- npm run test:ui và npm run test:home-ui: PASS sau khi gỡ manifest, offline.html và hai icon PWA không còn tham chiếu. Giữ pwa.js/sw.js để gỡ cache cài đặt cũ.
- Đã kiểm tra link tài liệu, mẫu đủ năm topic và file không chứa credential thật. Bản báo cáo và ảnh mô hình giữ nguyên.

## Phần mềm

- npm test ngày 30/11/2026: **56/56 PASS**, 0 fail, skip hoặc cancel; gồm năm ca gas. [Log đầy đủ](experiments/software-tests-20261130.txt).
- npm run build ngày 30/11/2026: PASS.
- Các test tự động dùng database biệt lập và thiết bị mô phỏng; log này là kết quả kiểm thử phần mềm.

## Phần cứng và hồ sơ

Nhóm xác nhận mô hình ESP32 đã ghép và demo hoàn tất. Ngày 02/12/2026, firmware bàn giao được đồng bộ vào [firmware/](../firmware/README.md), giữ nguyên mã nhóm cung cấp. [Sơ đồ và ảnh mô hình](../firmware/image/README.md) cùng [báo cáo](../Bao_cao_IOT.docx) nằm trong repository.

Các mô tả chờ ghép/chờ bàn giao của sketch nền đã được thay bằng thông tin bản bàn giao. [REVIEW](../firmware/REVIEW.md) ghi rõ hành vi thực tế của firmware để đối chiếu khi chạy lại; không tự gán kết quả cho từng ca đo không có số liệu riêng.

## AI

Thực nghiệm mô phỏng có nhãn: RNN precision 0,778, recall 1, F1 0,875; KDE F1 1 trên 24 lượt fixture. Baseline persistence có sai số dự báo thấp hơn RNN trong chuỗi trơn của phép thử. Đây là số liệu synthetic, không phải độ chính xác đo trên cảm biến/người dùng thật. [Báo cáo thí nghiệm](experiments/ai-synthetic-report.json).

## Ghi kết quả từng lượt chạy

[DEMO-RESULTS-TEMPLATE.csv](DEMO-RESULTS-TEMPLATE.csv) là mẫu trống cho các lần chạy tiếp theo. Điền ngày, commit, môi trường, actual và minh chứng quan sát được; file mẫu không phải nhật ký kết quả demo của nhóm.
