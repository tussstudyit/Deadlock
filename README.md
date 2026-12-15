# ĐỀ TÀI 13: DEADLOCK DETECTION — PHÁT HIỆN VÀ KHÔI PHỤC BẾ TẮC TRÊN HỆ THỐNG BẰNG C

Đồ án cuối kỳ học phần **Lập trình hệ thống (Lớp học phần 4)** — Nhóm 4 thành viên.

---

## 1. Phân chia Module cho 4 thành viên

Để cả 4 thành viên làm việc song song không xảy ra xung đột mã nguồn (Git merge conflict), dự án được chia thành 4 phần độc lập gắn kết qua hợp đồng giao diện chung `include/deadlock.h`:

| Thành viên | Nhiệm vụ chính | Các tệp phụ trách |
| :--- | :--- | :--- |
| **Thành viên 1 (Nhóm trưởng)** | Khung dự án, Header chung, Giao diện CLI & Module Giám sát đa luồng POSIX thời gian thực | `.gitignore`, `Makefile`, `README.md`, `include/deadlock.h`, `src/main.c`, `src/pthread_monitor.c` |
| **Thành viên 2** | Module phát hiện Deadlock cho hệ thống **Đa cá thể (Matrix Algorithm)** & Khôi phục nạn nhân (Recovery) | `src/matrix_detector.c` |
| **Thành viên 3** | Module phát hiện Deadlock cho hệ thống **Đơn cá thể (RAG -> WFG)** & Thuật toán **DFS 3 màu** tìm chu trình | `src/graph_detector.c` |
| **Thành viên 4** | Bộ 6 kịch bản dữ liệu kiểm thử chuẩn & Script chạy kiểm thử tự động toàn hệ thống | `data/*.txt`, `scripts/run_tests.sh` |

---

## 2. Hướng dẫn biên dịch & kiểm thử (Unix / NetBSD / Linux)

```sh
# Kiểm tra biên dịch độc lập từng module (khi chưa merge đủ 4 phần)
make check-live     # Thành viên 1
make check-matrix   # Thành viên 2
make check-graph    # Thành viên 3

# Biên dịch toàn bộ hệ thống sau khi đủ 4 thành viên đã push code
make clean && make

# Chạy toàn bộ bộ kiểm thử tự động (7/7 kịch bản)
make test
```
