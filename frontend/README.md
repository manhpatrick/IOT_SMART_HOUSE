# Frontend web desktop

- public/index.html: admin tại /.
- public/home.html: operator/viewer tại /app.
- public/login.html: đăng nhập/đăng ký.
- public/assets/: JavaScript, CSS, biểu đồ và trang AI/điều khiển.
- styles.css: nguồn Tailwind, build ra public/assets/app.css.

Từ gốc repo chạy npm run build hoặc npm run css:watch. Express phục vụ frontend; không có server FE riêng. Giao diện hiện dùng web desktop, không có luồng cài PWA/mobile.

assets/pwa.js và sw.js được giữ để gỡ service worker/cache NODO của các lần cài cũ. Chúng không đăng ký PWA mới và vẫn được các trang/route hiện tại tham chiếu.
