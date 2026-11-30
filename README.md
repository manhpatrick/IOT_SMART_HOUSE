# Hệ thống IoT thông minh — NODO Admin

## Hồ sơ nộp

- File báo cáo: **Bao_cao_IOT.docx**
- [Sơ đồ nối dây và ảnh mô hình](firmware/image/README.md).
- [Hướng dẫn demo](docs/EXAM-GUIDE.md).

NODO là hệ thống nhà thông minh ứng dụng IoT để giám sát môi trường, điều khiển thiết bị từ xa và cảnh báo khi phát hiện bất thường. Nguyên mẫu sử dụng một ESP32 tích hợp cảm biến nhiệt độ, độ ẩm DHT11, ánh sáng LDR và khí gas MQ-2, kết hợp với đèn, quạt và còi. Dữ liệu được truyền qua MQTT tới backend, lưu trữ trong MongoDB và cập nhật trên giao diện web theo thời gian thực.

Hệ thống tổ chức theo cấu trúc nhà → phòng → thiết bị, hỗ trợ quản lý nhiều không gian với ba vai trò: Admin quản lý tài khoản và vòng đời thiết bị, giám sát toàn hệ thống; Operator quản lý nhà, phòng, nhận thiết bị, cấu hình ngưỡng và điều khiển từ xa; Viewer theo dõi dữ liệu trong các nhà được chia sẻ quyền xem.

Bên cạnh các quy tắc tự động và điều khiển bằng giọng nói, NODO tích hợp RNN để phát hiện bất thường nhiệt độ, độ ẩm và KDE để nhận diện giờ đăng nhập khác với thói quen tài khoản. Phần mềm được triển khai bằng Docker, giúp thống nhất môi trường cài đặt và vận hành.
Giao diện web desktop: admin tại `/`, operator/viewer tại **`/app`**. Nút Đăng xuất ở header hủy phiên server và về trang login.

Operator có trang riêng **`/app#control`** cho manual và micro tiếng Việt, xem trước/xác nhận trước khi gửi lệnh. Trang thiết bị chỉ chỉnh ngưỡng/xem số đo. [Cách dùng và giới hạn voice](docs/REMOTE-CONTROL.md).

**Express 5 + MongoDB/Mongoose + HTML/JavaScript + Tailwind 4 + MQTT + WebSocket.** User, thiết bị, telemetry, lệnh, cảnh báo, audit và session đều lưu trong MongoDB. Khi `DEMO_MODE=true`, hai node được giả lập, dữ liệu vẫn lưu vào MongoDB thật.

## Kiến trúc

```mermaid
flowchart LR
  ESP[ESP32 thật: firmware + cảm biến + đầu ra] <-->|MQTT| Broker[MQTT broker bên ngoài]
  Broker <-->|MQTT| App[Express + AI worker]
  App <--> DB[(MongoDB)]
  Browser[Web desktop admin, operator và viewer] <-->|HTTPS / WebSocket| Proxy[Caddy]
  Proxy <--> App
```

Bản Docker HTTPS chứa App/Caddy và dùng Atlas/broker bên ngoài. Bản Docker local chứa App/MongoDB; chạy docker:mqtt để kết nối broker lab thay simulator. Nhóm xác nhận đã demo phần cứng; sơ đồ và ảnh được lưu tại hardware/. Firmware trong repo giữ nguyên theo yêu cầu nhóm, xem firmware/README.md để biết trạng thái phiên bản.

## Chạy

Yêu cầu Node.js 24+ và MongoDB Atlas. Đọc [hướng dẫn Atlas](docs/MONGODB-ATLAS.md) nếu cần lấy URI.

Lần đầu lấy mã nguồn và cài thư viện trong PowerShell:

```powershell
git clone https://github.com/manhpatrick/H-th-ng-IOT-th-ng-minh.git iot-admin
cd iot-admin
npm.cmd install
Copy-Item .env.example .env
```

Điền URI Atlas vào `.env` vừa tạo. Nếu đã có `.env` riêng, dùng file hiện có:

```dotenv
MONGODB_URI=mongodb+srv://USER:PASSWORD@CLUSTER.mongodb.net/iot_admin?retryWrites=true&w=majority
MONGODB_DB_NAME=iot_admin
PORT=3080
DEMO_MODE=true
```

`USER/PASSWORD` là tài khoản database của Atlas, không phải tài khoản đăng nhập web admin. Password có ký tự đặc biệt cần URL encode. `.env` được ignore bởi Git.

```powershell
npm.cmd run db:check
npm.cmd run build
npm.cmd run dev
```

Mở **http://127.0.0.1:3080**. Nếu chưa điền URI hoặc database không kết nối được, server báo lỗi và không mở HTTP. Không tự chuyển sang SQLite hay một database giả thay thế.

Trong VS Code: **Ctrl+Shift+B** chạy task **NODO: npm run dev**. **Terminal → Run Task → NODO: Kiểm tra MongoDB** để kiểm tra kết nối. Task Build/Watch Tailwind và npm scripts vẫn dùng được.

## Tài khoản demo

Database mới được khởi tạo tự động khi chạy lần đầu. Database đã có user sẽ được giữ nguyên.

| Vai trò | Email | Mật khẩu |
| --- | --- | --- |
| Admin | admin@nodo.local | Admin@12345 |
| Operator | operator@nodo.local | Operator@12345 |
| Viewer | viewer@nodo.local | Viewer@12345 |

Đây là tài khoản demo. Khi dùng phần cứng/triển khai thật, đặt `DEMO_MODE=false`, `ADMIN_EMAIL`, `ADMIN_PASSWORD` ít nhất 12 ký tự và `SESSION_SECRET` ít nhất 32 ký tự trước khi khởi tạo database mới.

## Cấu trúc nộp dự án

Các thư mục được tách theo yêu cầu đề bài. `package.json`, lockfile và `.env` đặt ở gốc; vẫn chạy `npm run dev` tại gốc repo. Backend giữ cách chia controller/routes/services đã dùng trước đây.

```text
iot-admin/
├── README.md                    Tổng quan, cách chạy và trạng thái bàn giao
├── firmware/                    Firmware ESP32 nền + review; chưa khớp BE
├── backend/
│   ├── config/env.js            Đọc cấu hình môi trường
│   ├── src/server.js            Entry point
│   ├── src/app.js               Express, session, API, WebSocket, static FE
│   ├── src/ai/                  Elman RNN, circular KDE, worker huấn luyện
│   ├── src/controller/          Xử lý HTTP request
│   ├── src/routes/              Định tuyến API
│   ├── src/middleware/          Auth, phân quyền, CSRF, lỗi
│   ├── src/services/            MQTT, IoT, AI, nhà/phòng, session, audit
│   ├── src/validation/          Schema dữ liệu API/MQTT
│   ├── src/utils/               Defaults, khóa trong process, HTTP errors
│   └── scripts/                 In gói MQTT mẫu, thực nghiệm AI synthetic
├── frontend/
│   ├── styles.css               Nguồn Tailwind
│   └── public/                  HTML, assets, manifest, service worker
├── database/
│   ├── models/                  Schema Mongoose và index
│   ├── mongodb.js               Kết nối và khởi tạo collection/index
│   ├── seed-data.js             Bootstrap, dữ liệu demo khi được bật
│   ├── check-connection.js      Kiểm tra DB, không in mật khẩu
│   └── migrate-sqlite.js        Migration từ SQLite cũ, đọc nguồn read-only
├── deployment/                  Dockerfile, Compose local/HTTPS, mẫu broker
├── hardware/                    Sơ đồ nối dây, ảnh mô hình và GPIO
├── tests/                       API, AI, migration, browser desktop/mobile
├── docs/                        Hướng dẫn, đối chiếu yêu cầu, kết quả AI
├── .vscode/                     Task chạy dự án
├── .env                         URI/secret local, được Git bỏ qua
└── .env.example                 Mẫu cấu hình trong repository
```

Luồng BE: **Route → Middleware → Controller → Service/Model → MongoDB**. Express phục vụ `frontend/public/`; đường dẫn trên trình duyệt vẫn là `/`, `/app`, `/assets/...`. Không có server frontend thứ hai. Việc đổi thư mục không đổi database, ID hay API.

Startup bổ sung nhà/phòng cho node cũ theo owner/location, giữ dữ liệu cũ; viewer chuyển sang phạm vi toàn nhà. Xem migration trong HOMES-AND-MOBILE trước khi dùng dữ liệu thật. Xem [bảng đối chiếu yêu cầu và phần còn thiếu](docs/REQUIREMENTS-STATUS.md).

## Docker

Cấu hình và quy trình xác minh: [deployment/README.md](deployment/README.md). Chạy demo phần mềm bằng MongoDB trong container riêng, không cần sửa `.env` Atlas:
