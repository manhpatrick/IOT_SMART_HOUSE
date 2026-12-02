# Đối chiếu yêu cầu đồ án và bản bàn giao

Cập nhật 02/12/2026 theo đề IoT và ứng dụng. Nhóm đã ghép và demo mô hình một ESP32; firmware bàn giao được lưu trong repo. Hai node cho nhóm bốn người là khuyến nghị, mức tối thiểu của đề là một thiết bị vật lý.

## AI đáp ứng bảy nội dung trình bày như thế nào?

**Chức năng chính:** phát hiện dữ liệu môi trường bất thường bằng residual dự báo RNN. **Chức năng bổ sung:** phát hiện sự kiện đăng nhập lệch thói quen bằng circular KDE, gắn với tài khoản và audit của chính hệ thống. Cả hai xử lý dữ liệu nghiệp vụ cục bộ; không phải chatbot/API AI rời rạc.

| Nội dung thầy yêu cầu | AI cảm biến | AI giờ đăng nhập |
| --- | --- | --- |
| Nguồn và đặc điểm dữ liệu | Telemetry theo device ID, timestamp, nhiệt độ °C và độ ẩm %RH; nguồn demo/hardware/unknown. Chuỗi thời gian của một node climate | Login thành công do server ghi; lịch sử theo từng tài khoản, tối đa 1.000 sự kiện/90 ngày; có thể import audit cũ |
| Tiền xử lý | Lọc giá trị sai; sắp theo thời gian; lấy mẫu cuối bucket 10 giây đã đóng; không nội suy khoảng mất mạng; chuẩn hóa bằng train; cửa sổ 12 điểm | Quy đổi Asia/Ho_Chi_Minh thành phút trong ngày; thời gian tuần hoàn 24 giờ; tối đa một mẫu/giờ/ngày, trọng số cân bằng theo ngày; loại hiện tại/tương lai và anomaly chưa xác nhận |
| Mô hình/thuật toán | Elman RNN, 2 input → 8 hidden tanh → 2 output tuyến tính. Không phải LSTM. Dự báo bước tiếp theo rồi chấm sai số | Circular Gaussian KDE, bandwidth 60 phút; density thấp là giờ ít gặp. Mô hình thống kê học từ dữ liệu, không phải rule cấm đăng nhập ban đêm |
| Huấn luyện/cấu hình | Tối thiểu 360 điểm đều sau resample; split 60/20/20 theo thời gian trước tạo cửa sổ; BPTT/Adam, tối đa 40 epoch, early stop; hiệu chỉnh ngưỡng từ validation | Tối thiểu 6 mẫu giờ hợp lệ/1 ngày để đánh giá sơ bộ; học lại theo lịch sử + seed nếu bật; một ngày dùng leave-one-slot-out, nhiều ngày dùng leave-one-day-out, hiệu chỉnh median/MAD; không cần gradient/epoch |
| Chỉ số đánh giá | MAE/RMSE theo °C/%RH, loss, baseline persistence; precision/recall/F1 trên tập test có nhãn; cần đo thêm báo giả/giờ và độ trễ thực tế | Precision/recall/F1, confusion matrix trên fixture giờ thường/hiếm; cần đánh giá lịch sử thực có xác nhận, tỷ lệ báo giả và cold start |
| Kết quả thử nghiệm | Synthetic 132 điểm: TP=14, TN=114, FP=4, FN=0; precision 0,778; recall 1; F1 0,875 | Synthetic 24 sự kiện: TP=12, TN=12, FP=0, FN=0; F1=1 trên bộ fixture đơn giản |
| Tích hợp hệ thống | MQTT → Telemetry → queue suy luận → AiResult/Alert → API và panel AI; 2 bucket bất thường mở cảnh báo, 3 bình thường kết thúc | Password hợp lệ → phân tích lịch sử trước lần hiện tại → LoginEvent/AccountAlert → banner và trang AI; chính chủ xác nhận “Đây là tôi/Không phải tôi” |

Đã có code, UI, tests và báo cáo synthetic tái hiện được. **Chưa hoàn chỉnh bằng chứng AI thực tế**: cần dữ liệu từ ESP32, nhãn độc lập, lịch sử đăng nhập thực đủ ngày và demo trực tiếp. Nhãn source=hardware chỉ là chế độ nhận MQTT, không tự chứng minh dữ liệu đo vật lý. Không gọi F1=1 của fixture là “100% phát hiện hacker”.

Trên chuỗi synthetic trơn, persistence dự báo tốt hơn RNN: MAE nhiệt độ 0,035 so với 0,079°C; độ ẩm 0,060 so với 0,249%RH. Giữ kết quả này trong báo cáo; chưa có cơ sở khẳng định RNN vượt baseline trên dữ liệu thật. Các metric phát hiện bên trên là **point-level**, chưa đánh giá chính sách cảnh báo hai bucket liên tiếp.

Không có nhãn độc lập trong dữ liệu train thực thì report để detection_metrics=null. AI không tự khóa user, điều khiển quạt hoặc khẳng định thiết bị hỏng. Thông số vượt ngưỡng, offline và fault vẫn dùng quy tắc riêng; RNN không thay thế chúng.

Mã: `backend/src/ai/`, `backend/src/services/ai.service.js`, `database/models/ai-*`, `login-event.model.js`, `account-alert.model.js`, `frontend/public/assets/ai-panel.js`. Chi tiết: [AI-GUIDE](AI-GUIDE.md). Kết quả đã lưu: [báo cáo synthetic](experiments/ai-synthetic-report.json). Tái hiện: `npm run ai:demo` (xuất file mới vào `.artifacts/`, không sửa Atlas).


## Docker, realtime và hồ sơ

| Nội dung | Thành phần tương ứng |
| --- | --- |
| Thiết bị | ESP32, DHT11, LDR, MQ-2, đèn/quạt/còi; firmware và cấu hình mẫu trong firmware/ |
| Giao thức | MQTT topic telemetry/status/command/config/ack, REST API và WebSocket |
| Quản lý | User/role, nhà/phòng, claim/invite, lifecycle, cấu hình, lịch sử, cảnh báo và audit |
| Phần mềm | Express, MongoDB, web desktop ba role, RNN và KDE |
| Docker | App/MongoDB local, MQTT overlay; broker ngoài container |
| Hồ sơ | Bao_cao_IOT.docx, sơ đồ sequence, sơ đồ nối dây và ảnh mô hình |
| Kiểm thử tự động | 56/56 ca đạt ngày 30/11; log ở docs/experiments/ |

[Trạng thái bàn giao](CURRENT-STATUS.md), [kiểm thử](VALIDATION.md), [kịch bản demo](EXAM-GUIDE.md), [sơ đồ và ảnh](../firmware/image/README.md).

## Hướng phát triển

HTTPS/MQTT TLS công khai, OTA, buffer telemetry offline, sao lưu/khôi phục và mở rộng tải nhiều replica. Thu thêm dữ liệu cảm biến có nhãn và lịch sử đăng nhập thực để đánh giá AI. Các khác biệt về manual, thời gian và reconnect của sketch hiện tại được mô tả cụ thể tại [REVIEW](../firmware/REVIEW.md).
