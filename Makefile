# Makefile cho Do an Cuoi ky De 13: Deadlock Detection
# Moi truong: NetBSD 10.0 / Linux POSIX (GCC)

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -pthread -Iinclude
LDFLAGS = -pthread

TARGET  = deadlock_detector
SRCS    = src/main.c src/matrix_detector.c src/graph_detector.c src/pthread_monitor.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

src/%.o: src/%.c include/deadlock.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	sh scripts/run_tests.sh

clean:
	rm -f $(TARGET) src/*.o
