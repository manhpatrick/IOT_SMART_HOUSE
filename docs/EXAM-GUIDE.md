# Demo và kiểm tra trước thi — một ESP32

Rà soát 16/11/2026 theo đề bài nhóm cung cấp, đặc biệt mục 4.2–4.6, 5.2, 6–8. Người dùng xác nhận **phần cứng đã ghép với hệ thống**. Đây là kế hoạch thử; không tự đánh dấu các ca phần cứng PASS khi chưa có kết quả/log riêng.

## 1. Phạm vi cần nói đúng

- Một ESP32 là một node; DHT11 cho nhiệt độ/độ ẩm, LDR cho ánh sáng, MQ-2 cho gas. Cả node thuộc một phòng trong nhà của operator; không chia các cảm biến cùng node thành các phòng khác nhau.
- Admin quản lý tài khoản, thiết bị, bàn giao, vòng đời và giám sát nhiều nhà. Admin không có nhà riêng theo nghiệp vụ và không điều khiển actuator thủ công.
- Operator là chủ nhà trong phạm vi hiện tại: tạo phòng, nhận node bằng mã claim, chỉnh ngưỡng, điều khiển và mời viewer. Viewer chỉ xem nhà được cấp quyền.
- MQTT credential của ESP32, tài khoản đăng nhập web và mã claim là ba thứ khác nhau.
- Chỉ demo web desktop. Docker chạy app/backend/frontend và MongoDB local; broker lab chạy riêng trên laptop, firmware chạy trên ESP32.
- AI cảm biến là Elman RNN cho nhiệt độ/độ ẩm. AI đăng nhập là circular KDE, không phải RNN. Gas/đèn/quạt theo ngưỡng là rule, không gọi là AI.
- Một node vật lý đáp ứng mức tối thiểu mục 4.2; hai node cho nhóm bốn người là khuyến nghị.

## 2. Chuẩn bị trước khi lên demo

1. Đồng bộ **firmware đang nạp trên board** vào repo cùng thư viện/phiên bản, cấu hình mẫu và GPIO. Sketch hiện lưu trong repo vẫn tự ghi là legacy; không mặc định đó là đúng bản vừa ghép. Không commit secrets.h/mật khẩu thật.
2. Chốt Device ID, firmware version, nhà/phòng của operator và broker host/port. Nếu ESP32 dùng broker laptop thì dùng IP LAN laptop, không dùng 127.0.0.1 hay host.docker.internal.
3. Mở Docker Desktop và giữ broker đang chạy. Từ gốc repo chạy:

   ```powershell
   npm.cmd run docker:mqtt
   docker compose -f deployment/compose.local.yaml -f deployment/compose.mqtt-lab.yaml ps
   ```

   Nếu cần build bản code mới, dùng `npm.cmd run docker:mqtt:build` trước buổi thi. Không chạy thêm npm run dev cùng cổng. `docker:up` là chế độ mô phỏng, không dùng cho lượt ESP32 thật.
4. Mở admin tại http://127.0.0.1:3080/ và operator/viewer tại http://127.0.0.1:3080/app bằng browser profile riêng để không ghi đè session.
5. Kiểm tra app/Mongo healthy, HARDWARE MODE, broker kết nối, node online, số đo mới. Ba trạng thái app/broker/node phải kiểm tra riêng.
6. Dừng MQTTX nếu đang dùng cùng clientId với board. Bật Serial Monitor; sắp board/quạt/đèn/còi sao cho giảng viên quan sát được.
7. Lưu ngưỡng ban đầu; đảm bảo không có command pending. Chuẩn bị đoạn dữ liệu bình thường để train RNN, tối thiểu 360 bucket 10 giây (~1 giờ đều), không chỉ 360 packet gửi dồn.
8. Train và xem thử báo cáo AI trước, chuẩn bị bằng chứng thử bất thường. KDE local có seed khi AI_LOGIN_SEED=true; nói rõ đây là dữ liệu khởi tạo kết hợp login thực.
9. Chuẩn bị request thử quyền viewer bằng đúng session/CSRF của viewer. Không dùng cookie operator rồi gọi đó là test viewer.
10. Tập cả luồng, bấm giờ, quay video dự phòng. Không reset DB/xóa volume hoặc decommission node duy nhất trước các bước cần điều khiển.

## 3. Luồng thi 5–7 phút

Đề yêu cầu demo 5–7 phút và demo trực tiếp AI nếu có. Bảng dưới là mục tiêu tập 7 phút, không phải thời gian đã đo. Đăng nhập/profile, provision, dữ liệu AI và các cửa sổ nên chuẩn bị sẵn; nếu thực tế cần lâu hơn thì tập rút thao tác hoặc thống nhất thêm thời gian, không bỏ offline, cấu hình, thao tác sai quyền hay khóa node.

| Thời gian mục tiêu | Ca | Trình diễn |
| --- | --- | --- |
| 0:00–0:20 | D01 | Container và kiến trúc một node |
| 0:20–1:10 | D02–D03 | Ba vai trò; kích hoạt/nhận thiết bị vào nhà/phòng |
| 1:10–1:40 | D04 | Số đo thật cập nhật trên web, đúng node |
| 1:40–2:25 | D05–D06 | Đổi ngưỡng, ACK, bật/tắt đầu ra thật |
| 2:25–3:00 | D07 | Cảnh báo gas/còi và xác nhận |
| 3:00–3:45 | D08 + D11 | Ngắt mạng node, trong lúc chờ offline thử viewer bị từ chối; nối lại |
| 3:45–4:45 | D09 | RNN: báo cáo/biểu đồ, kết quả suy luận và cảnh báo |
| 4:45–5:25 | D10 | KDE: login thật, phân bố giờ, score/ngưỡng và kết quả lưu |
| 5:25–6:15 | D12 | Khóa node, chứng minh broker từ chối, mở lại nếu cần |
| 6:15–7:00 | D13–D14 | Nhật ký đúng nhà/operator, đăng xuất |

Nếu timeout offline/reconnect lâu hơn dự tính, tiếp tục quan sát trong lúc trình bày AI; không đổi ngưỡng chỉ để làm đẹp thời gian. Voice, CSV, mời viewer trực tiếp và chờ đủ lease 5 phút là phần mở rộng khi còn thời gian; cần test trước.

## 4. Các bước từng kịch bản

### D01 — Khởi chạy bằng Docker

1. Chỉ ra app/MongoDB đang chạy bằng lệnh ps hoặc Docker Desktop.
2. Mở web và Cài đặt, chỉ trạng thái broker và số node.
3. Giải thích luồng cảm biến → ESP32 → MQTT → backend → MongoDB → web; chiều ngược là lệnh → MQTT → ESP32 → ACK.

**Đạt:** web hoạt động từ container, không cần npm dev; không nhầm broker connected với ESP32 online. Broker ngoài Docker vẫn hợp lệ, cần mô tả đúng triển khai.

### D02 — Đăng nhập và phân biệt vai trò

1. Đăng nhập admin, chỉ danh sách nhà/thiết bị/người dùng.
2. Đăng nhập operator ở profile riêng, mở nhà và phòng thuộc quyền mình.
3. Mở viewer đã được mời, đối chiếu quyền xem và quyền điều khiển.

**Đạt:** admin giám sát, operator vận hành, viewer chỉ xem; không cần giao diện app điện thoại.

### D03 — Đăng ký/kích hoạt và bàn giao thiết bị

1. Trước buổi: admin đăng ký đúng ID, provision credential riêng rồi bàn giao cho bạn nạp firmware. Không trình chiếu mật khẩu.
2. Với node chưa bàn giao, admin tạo mã claim; operator chọn nhà/phòng và nhập mã nhận.
3. Admin kích hoạt nếu node đang provisioned; bật board và quan sát heartbeat.
4. Mở lại nhà/phòng và hồ sơ node để đối chiếu owner/ID/lifecycle/firmware.

**Đạt:** một mã dùng một lần; node vào đúng nhà/phòng. Nếu node hiện đã được claim thì không xóa quyền/reset dữ liệu để diễn lại: chuẩn bị ca kích hoạt hợp lệ trước buổi và trình bày lịch sử claim đã làm. Đề cho phép demo đăng ký **hoặc** kích hoạt, không bắt nhập lại credential từ đầu.

### D04 — Dữ liệu cảm biến và realtime

1. Operator chọn đúng ESP32; admin chọn cùng ID trong Dữ liệu cảm biến.
2. Đối chiếu thời gian/nhiệt độ/độ ẩm/ánh sáng/gas trên Serial và web.
3. Che/chiếu LDR, quan sát điểm mới trên biểu đồ/bảng mà không reload trang.
4. Khi có thời gian, đổi khoảng thời gian và xuất CSV, kiểm tra ID/đơn vị.

**Đạt:** một node có đủ bốn chỉ số; không trộn số liệu node khác. Gas là ADC raw 0–4095, ánh sáng là % tương đối; chưa gọi ppm/lux nếu chưa hiệu chuẩn.

### D05 — Cấu hình ngưỡng và tự động

1. Lưu ngưỡng hiện tại; gửi ngưỡng bật/tắt đèn hoặc quạt phù hợp số đo thật.
2. Mở lịch sử lệnh: pending → ACK applied; đối chiếu cấu hình đã xác nhận.
3. Cho số đo đi qua ngưỡng bằng thay đổi ánh sáng hoặc ngưỡng kiểm thử. Quan sát đầu ra thật; thử vùng giữa hai ngưỡng hysteresis.
4. Khôi phục cấu hình ban đầu và chờ ACK.

**Đạt:** lưu form chưa đủ chứng minh board đã áp dụng; phải có ACK và hoạt động thực. Không cần chuyển Auto/Manual.

### D06 — Điều khiển từ xa

1. Operator vào trang Điều khiển, chọn đúng node online.
2. Gửi bật/tắt đèn hoặc quạt khi không có điều kiện bảo vệ xung đột.
3. Quan sát actuator thật, ACK và lịch sử lệnh; đối chiếu trạng thái phản hồi.
4. Nếu còn thời gian, dùng micro → xem lệnh đã nhận dạng → xác nhận gửi. Không cho phép micro tự gửi khi chưa xác nhận.

**Đạt:** không báo thành công chỉ từ MQTT PUBACK. Chính sách phần mềm giữ lệnh tay 300 giây theo đầu ra; phải thử board riêng để xác nhận firmware thực thi đúng. Cảnh báo nhiệt/gas vẫn có ưu tiên.

### D07 — Gas, còi và xử lý cảnh báo

1. Đọc gas nền và lưu ngưỡng cũ. Thử quy tắc bằng cách đặt ngưỡng hợp lệ quanh ADC nền, chờ ACK và số đo mới; không tạo rò khí/lửa.
2. Quan sát cảnh báo trên web, còi thật và phản hồi trạng thái.
3. Operator bấm Xác nhận; admin kiểm tra cùng cảnh báo đã được tiếp nhận.
4. Trong lúc gas còn cảnh báo, thử tắt còi: phải bị chặn theo chính sách.
5. Khôi phục ngưỡng; chờ số đo đạt gasClearThreshold để kiểm tra kết thúc cảnh báo và còi.

**Đạt:** open = chưa tiếp nhận; acknowledged = đã tiếp nhận, sự cố có thể còn; resolved = điều kiện bất thường đã hết. Xác nhận không tự làm hết gas hoặc tắt còi. Nếu đổi ngưỡng để test thì nói đây là kiểm thử quy tắc, không phải chứng minh rò gas thật.

### D08 — Mất mạng và phục hồi

1. Giữ laptop/backend/broker chạy; ngắt riêng Wi-Fi ESP32 hoặc tắt nguồn board.
2. Đo từ lúc ngắt tới khi offline; chỉ cảnh báo và việc chặn điều khiển.
3. Khôi phục mạng/nguồn, quan sát board tự reconnect, heartbeat và số đo mới.
4. Kiểm tra lệnh cũ không tự phát lại. Với reset nguồn, bootId phải đổi.

**Đạt:** UI không trình bày trạng thái đầu ra cũ như hiện tại. Mặc định timeout heartbeat 35 giây, nhưng dùng giá trị cấu hình thực; LWT và lịch kiểm tra có thể ảnh hưởng thời gian quan sát. Thử mất Wi-Fi khi board còn nguồn mới chứng minh được tự động local tiếp tục chạy; tắt nguồn không chứng minh điều đó.

### D09 — AI cảm biến: RNN

1. Trước buổi thu dữ liệu bình thường của đúng node ít nhất ~1 giờ; operator vào AI, chọn Huấn luyện RNN, khoảng dữ liệu và xác nhận dữ liệu bình thường. Không trộn dữ liệu kích hoạt cảnh báo vào train mà không kiểm tra.
2. Theo dõi training/progress → ready. Có thể khởi tạo train sớm khi demo; không bắt đầu thu một giờ dữ liệu trên sân khấu, không hứa train xong trong vài giây.
3. Mở Kết quả mô hình: nguồn dữ liệu, chia train/validation/test, loss theo epoch, số đo–dự báo, MAE/RMSE và baseline.
4. Trên chuỗi mới, dùng biến đổi môi trường an toàn đã thử trước; đối chiếu score/ngưỡng. Hai bucket bất thường liên tiếp mới mở ai_anomaly; ba bucket normal mới kết thúc.
5. Mở cảnh báo tương ứng và xác nhận. AI không tự điều khiển quạt/còi.

**Đạt:** có model/report thật và suy luận gắn dữ liệu node, không chỉ mở biểu đồ. Vượt ngưỡng rule không chắc vượt score RNN; chỉ công bố kết quả quan sát. Fixture synthetic được phép minh họa nhưng phải ghi nguồn và không thay lượt ESP32. RNN chỉ dùng nhiệt độ/độ ẩm, chưa học gas/ánh sáng.

### D10 — AI giờ đăng nhập: KDE

1. Mở Biểu đồ học đăng nhập: histogram giờ và đường mật độ; chỉ số lượng dữ liệu khởi tạo/quan sát.
2. Đăng xuất rồi đăng nhập operator/viewer, mở Lịch sử và Chi tiết đánh giá.
3. Đối chiếu user/time/score/ngưỡng và snapshot của chính lần đăng nhập vừa xảy ra.
4. Nếu có cảnh báo, chính chủ chọn Đây là tôi hoặc Không phải tôi; kiểm tra trạng thái cập nhật.

**Đạt:** KDE cập nhật từ lịch sử hợp lệ trước lần login hiện tại; không có epoch/loss và không cần bấm train như RNN. Docker local seed 32 sự kiện/8 ngày/user một lần rồi kết hợp login thật. Lịch sử hiển thị không biến seed thành login thực. Login hiện tại có thể bình thường; muốn kiểm chứng giờ quen/hiếm dùng test cô lập có ghi nguồn, không sửa đồng hồ hệ thống. AI không tự khóa tài khoản hay kết luận bị hack.

### D11 — Viewer và thao tác không được cấp quyền

1. Viewer mở số đo/trạng thái của nhà được mời.
2. Gửi request điều khiển đã chuẩn bị bằng đúng session/CSRF viewer, cùng payload hợp lệ như operator.
3. Kiểm tra HTTP 403; actuator không đổi và không có lệnh điều khiển thành công.
4. Nếu đủ thời gian, operator thu hồi viewer; API đọc kế tiếp phải mất quyền.

**Đạt:** chặn ở backend, không chỉ ẩn nút. Kiểm thử bảo mật thứ hai có thể dùng D12 hoặc operator B truy cập node nhà A.

### D12 — Khóa/thu hồi quyền kết nối

1. Để board đang online và gửi dữ liệu, admin khóa thiết bị.
2. Quan sát client bị ngắt; thử reconnect bằng đúng credential node, kiểm tra log broker/Serial bị từ chối.
3. Xác nhận không tiếp tục nhận telemetry hợp lệ từ node bị khóa. Phân biệt bản tin đã lưu trước thời điểm khóa với bản tin mới.
4. Mở khóa/kích hoạt lại và chờ node tự nối lại nếu còn demo tiếp. Decommission chỉ thực hiện cuối cùng nếu không cần dùng lại node.

**Đạt:** chỉ đổi badge sang Khóa hoặc BE bỏ dữ liệu chưa đủ; đề yêu cầu chứng minh thiết bị không còn được phép kết nối. Không dùng account lab-admin/backend để đóng vai credential thiết bị.

### D13 — Quản trị nhiều nhà và audit

1. Admin chọn nhà kèm đúng tên operator, mở phòng/node và trạng thái.
2. Mở Nhật ký, lọc chính nhà đó.
3. Tìm các thao tác claim/kích hoạt/cấu hình/lệnh/xác nhận/khóa vừa làm, theo loại log hệ thống có ghi.

**Đạt:** biết ai làm gì, với node/nhà nào và khi nào. Một ESP32 vẫn chỉ là một board; không nhận có nhiều node vật lý chỉ vì giao diện hỗ trợ nhiều nhà.

### D14 — Đăng xuất

1. Bấm Đăng xuất, trở về trang login.
2. Gọi lại API bảo vệ bằng phiên cũ, kiểm tra 401.

**Đạt:** phiên server bị hủy, không chỉ điều hướng trang.

## 5. Những nội dung cần check lại

| Nhóm | Việc cần kiểm tra thực tế | Ưu tiên |
| --- | --- | --- |
| Firmware bàn giao | Code trong Git giống bản đang nạp; build/nạp lại được; phiên bản board/thư viện, GPIO/nguồn; không chứa secret | P0 |
| Luồng đầu cuối | DHT/LDR/MQ-2 → MQTT → Mongo/web và web → config/actuator → ACK → đầu ra thật | P0 |
| Định danh/giao thức | ID/credential riêng; topic đúng; timestamp UTC/NTP, bootId/seq, đơn vị; không hai client cùng clientId | P0 |
| ACK/lệnh | Không ACK → timeout ~15 giây; ACK sai node/trễ không thành applied; duplicate không thực thi lại; một pending/node | P0 |
| Mạng/dữ liệu | Offline/reconnect; heartbeat có nhưng telemetry ngừng → stale; fault không tự clear; không gửi số cũ như số mới | P0 |
| Khóa thiết bị | Broker ngắt và chặn reconnect bằng credential node; không chỉ badge/UI | P0 |
| Quyền | Viewer bị 403; operator B không đọc/điều khiển nhà A; admin không actuator; session logout vô hiệu | P0 |
| Điều khiển kết hợp | Giữ lệnh tay 5 phút trên board, hết hạn về rule; gas/nhiệt ưu tiên; hysteresis không chập chờn | P1 |
| Khôi phục | Reset board giữ ngưỡng theo chính sách; restart Docker giữ DB/model; seed login không lặp; không down -v | P1 |
| Retained status | Tắt board rồi khởi động lại BE/broker: retained online cũ không làm node online giả. T19 vẫn là điểm cần xác minh/sửa nếu tái hiện | P1 |
| AI | RNN đủ dữ liệu/model/test độc lập, loss/metric/baseline; KDE snapshot/login thật/nguồn seed; ghi cả báo giả và giới hạn | P0 nếu trình bày AI |
| Đo lường | Ít nhất 20 lệnh và 20 mẫu đo độ trễ; offline/reconnect; chạy ổn định 30–60 phút; báo kết quả thực | P1 |
| Bài nộp | Sơ đồ, báo cáo, slide, bằng chứng, đóng góp Git từng người và tag/release cuối | P0 trước hạn nộp |

Mục 4.5 yêu cầu ít nhất hai kiểm thử bảo mật: nên chọn viewer → actuator bị 403 và node bị khóa → broker từ chối; thử thêm ACL sai topic. Chọn payload hợp lệ và session hợp lệ để không nhầm lỗi input/CSRF thành lỗi phân quyền.

Khi đo phi chức năng, ghi phương pháp và dữ liệu thô: sensor→web tính từ timestamp lấy mẫu/Serial đến lúc giao diện cập nhật (đồng bộ đồng hồ hoặc quay cùng khung); command→ACK đo từ lúc gửi đến ACK, quan sát riêng thời điểm actuator thật đổi. Ghi cả timeout/thất bại và min/median/p95/max. Đếm mất gói bằng tập bootId/seq đã phát so với bản ghi hợp lệ lưu được trong cùng phiên; loại duplicate và ghi riêng gói bị validation từ chối, không lấy số điểm biểu đồ đã giới hạn làm số gói nhận. Chạy ổn định 30–60 phút, ghi số lần reset/reconnect và khoảng mất dữ liệu.

## 6. Bằng chứng AI và hồ sơ thầy yêu cầu

| Nội dung AI | RNN cảm biến | KDE đăng nhập |
| --- | --- | --- |
| Nguồn/đặc điểm | CSV đúng node, khoảng thu, nhiệt độ/độ ẩm; ghi rõ phần thật/synthetic | Sự kiện khởi tạo + login server, theo user; không gọi seed là người dùng thật |
| Tiền xử lý | Bucket 10 giây, cửa sổ 12; loại sai/thiếu; scaler chỉ học train | Giờ địa phương vòng 24h; tối đa một mẫu/giờ/ngày; lọc lịch sử hợp lệ |
| Thuật toán | Elman tanh RNN + Adam/BPTT, không phải LSTM | Circular Gaussian KDE, không phải RNN |
| Huấn luyện/cấu hình | Operator khởi tạo train, split 60/20/20 theo thời gian; tiến trình/loss | Học lại từ lịch sử khi login; seed một lần; hiệu chỉnh ngưỡng theo dữ liệu |
| Chỉ số | MAE/RMSE và baseline; precision/recall/F1 chỉ khi có nhãn test độc lập | Score/ngưỡng là kết quả một lần login; đánh giá chất lượng cần confusion matrix, báo giả và nhãn xác nhận |
| Kết quả thử | Report + mẫu normal/anomaly, thời gian và điều kiện thử; không lấy metric synthetic làm metric phần cứng | Kết quả giờ quen/hiếm trong test cô lập + login thật; không khẳng định 100% |
| Tích hợp | AiResult → ai_anomaly → trang Cảnh báo; AI để xem phân tích | LoginEvent → AccountAlert → chính chủ review |

Ngoài mã nguồn, check đủ: sơ đồ bối cảnh/use case, kiến trúc và các lớp, sơ đồ khối/nối dây, triển khai, ERD, API/MQTT, ít nhất hai sequence (telemetry và command–ACK), lifecycle, ma trận quyền, threat model; BOM/ảnh mạch, báo cáo 20–30 trang theo khuyến nghị, slide 8–12 trang, bảng phân công, video dự phòng, GitHub và tag/release cuối. Chưa làm OTA/buffer đồng bộ offline thì ghi hạn chế, không cần làm tất cả hướng nâng cao mục 5.3.

Ghi từng ca vào [DEMO-RESULTS.csv](DEMO-RESULTS.csv) với actual/trạng thái/bằng chứng; giữ NOT_RUN nếu chưa thử, không tự PASS từ việc đã ghép phần cứng. Chi tiết ca lỗi ở [TEST-PLAN](TEST-PLAN.md); lượt tập dài ở [DEMO-RUNBOOK](DEMO-RUNBOOK.md).
