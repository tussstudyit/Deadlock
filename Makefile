# Makefile cho Do an Cuoi ky De 13: Deadlock Detection (Nhom 4 thanh vien)
# Moi truong: NetBSD 10.0 / Linux POSIX (GCC)

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -pthread -Iinclude
LDFLAGS = -pthread

TARGET  = deadlock_detector
SRCS    = src/main.c src/matrix_detector.c src/graph_detector.c src/pthread_monitor.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean test check-live check-matrix check-graph

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

src/%.o: src/%.c include/deadlock.h
	$(CC) $(CFLAGS) -c $< -o $@

# Cac muc kiem tra bien dich doc lap cho tung thanh vien truoc khi merge
check-live: src/pthread_monitor.o
	@echo "[OK] Member 1 (pthread_monitor.c) compiled cleanly!"

check-matrix: src/matrix_detector.o
	@echo "[OK] Member 2 (matrix_detector.c) compiled cleanly!"

check-graph: src/graph_detector.o
	@echo "[OK] Member 3 (graph_detector.c) compiled cleanly!"

test: $(TARGET)
	sh scripts/run_tests.sh

clean:
	rm -f $(TARGET) src/*.o
