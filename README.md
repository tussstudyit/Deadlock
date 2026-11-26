# ĐỀ TÀI 13: DEADLOCK DETECTION — PHÁT HIỆN VÀ KHÔI PHỤC BẾ TẮC TRÊN HỆ THỐNG BẰNG C

Đồ án cuối kỳ học phần **Lập trình hệ thống (Lớp học phần 4)** — Trường Đại học Công nghệ Thông tin và Truyền thông Việt - Hàn (VKU) - Đại học Đà Nẵng.

---

## 1. Giới thiệu chung

Chương trình **`deadlock_detector`** được viết bằng ngôn ngữ C chuẩn POSIX (thử nghiệm trên **NetBSD 10.0 amd64** và **Linux** với trình biên dịch **GCC 10.5.0**), giải quyết bài toán phát hiện và khôi phục bế tắc (Deadlock) trên hệ thống ở **3 cấp độ**:

1. **Chế độ 1 — Hệ thống Đa cá thể tài nguyên (`--matrix`):**
   * Cài đặt **Thuật toán Ma trận phát hiện Deadlock** của Coffman & Silberschatz ($Available, Allocation, Request, Work, Finish$).
   * Liệt kê chính xác các tiến trình bị Deadlock cùng lượng tài nguyên thiếu hụt.
   * Tích hợp **Engine Khôi phục tự động (Deadlock Recovery)**: chọn tiến trình nạn nhân (Victim) giữ ít tài nguyên nhất để thu hồi cho đến khi hệ thống thoát khỏi bế tắc.
2. **Chế độ 2 — Hệ thống Đơn cá thể tài nguyên (`--graph`):**
   * Xây dựng **Đồ thị Cấp phát Tài nguyên (Resource Allocation Graph - RAG)** và tự động rút gọn sang **Đồ thị Chờ (Wait-For Graph - WFG)**.
   * Cài đặt thuật toán **DFS 3 màu (`WHITE`, `GRAY`, `BLACK`)** tìm chu trình có hướng, phân biệt chính xác cạnh ngược (*Back-Edge*) với cạnh chéo (*Cross-Edge*) và truy vết đường đi chu trình trên cả WFG lẫn RAG.
3. **Chế độ 3 — Giám sát Đa luồng POSIX Thời gian thực (`--live`):**
   * Mô phỏng 3 luồng `pthread_t` (`DB-Worker`, `Cache-Worker`, `Logger-Worker`) tranh chấp vòng tròn 3 khóa `pthread_mutex_t`.
   * Luồng giám sát ngầm **Watcher Daemon** quét bảng Lock Registry định kỳ mỗi 160ms, tự động phát hiện chu trình khóa chéo thời gian thực và kích hoạt **Preemptive Rollback** để giải cứu hệ thống.

---

## 2. Cấu trúc thư mục dự án

```text
deadlock_project/
├── Makefile                    # Biên dịch tự động với gcc -Wall -Wextra -O2 -pthread
├── README.md                   # Tài liệu hướng dẫn sử dụng
├── include/
│   └── deadlock.h              # Header giao diện chung & cấu trúc dữ liệu
├── src/
│   ├── main.c                  # Giao diện dòng lệnh CLI (--matrix, --graph, --live, --all)
│   ├── matrix_detector.c       # Thuật toán Ma trận đa cá thể & Victim Recovery
│   ├── graph_detector.c        # Đồ thị RAG -> WFG & Thuật toán DFS 3 màu
│   └── pthread_monitor.c       # Giám sát Deadlock thời gian thực trên POSIX Pthread
├── data/                       # Bộ 6 kịch bản dữ liệu kiểm thử chuẩn
│   ├── matrix_safe.txt
│   ├── matrix_deadlock.txt
│   ├── matrix_complex_multi.txt
│   ├── graph_safe.txt
│   ├── graph_deadlock_single.txt
│   └── graph_deadlock_multi.txt
└── scripts/
    └── run_tests.sh            # Script tự động chạy kiểm thử toàn bộ 7 kịch bản
```

---

## 3. Hướng dẫn Biên dịch và Thực thi (Unix / NetBSD / Linux)

### 3.1. Biên dịch chương trình
```sh
make clean && make
```

### 3.2. Chạy từng chế độ kiểm thử
```sh
# 1. Kiểm thử thuật toán Ma trận (Trạng thái An toàn & Trạng thái Deadlock + Khôi phục)
./deadlock_detector --matrix data/matrix_safe.txt
./deadlock_detector --matrix data/matrix_deadlock.txt
./deadlock_detector --matrix data/matrix_complex_multi.txt

# 2. Kiểm thử thuật toán Đồ thị RAG/WFG & DFS 3 màu
./deadlock_detector --graph data/graph_safe.txt
./deadlock_detector --graph data/graph_deadlock_single.txt
./deadlock_detector --graph data/graph_deadlock_multi.txt

# 3. Chạy giám sát Deadlock thời gian thực giữa các luồng POSIX Pthread
./deadlock_detector --live

# 4. Chạy tự động toàn bộ bộ kiểm thử (7/7 test cases)
make test
```
