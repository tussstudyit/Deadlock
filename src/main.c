/*
 * File: src/main.c
 * Module dieu phoi trung tam & Giao dien dong lenh CLI (Thanh vien 1 phu trach)
 * De tai 13: Deadlock Detection - Write a C program that could detect deadlock on a system
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "deadlock.h"

static void print_banner(void) {
    printf("======================================================================\n");
    printf("   HE THONG PHAT HIEN & KHOI PHUC BE TAC (DEADLOCK DETECTOR v1.0)     \n");
    printf("   Hoc phan: Lap trinh He thong - De 13 (NetBSD / POSIX C)            \n");
    printf("======================================================================\n");
}

static void print_usage(const char *prog) {
    print_banner();
    printf("Cu phap su dung:\n");
    printf("  %s --matrix <file_path>   : Chay thuat toan Ma tran da ca the & Recovery\n", prog);
    printf("  %s --graph  <file_path>   : Chay thuat toan Do thi RAG/WFG & DFS 3 mau\n", prog);
    printf("  %s --live                 : Chay giam sat Deadlock thoi gian thuc POSIX Pthread\n", prog);
    printf("  %s --all                  : Chay toan bo kich ban kiem thu tu dong\n", prog);
}

static int run_matrix_mode(const char *filepath) {
    MatrixSystem sys;
    print_banner();
    printf("[CHE DO 1: PHAT HIEN DEADLOCK HE THONG DA CA THE - MATRIX ENGINE]\n");
    printf("File du lieu dau vao: %s\n\n", filepath);

    if (load_matrix_file(filepath, &sys) != 0) {
        return EXIT_FAILURE;
    }
    print_matrix_state(&sys);

    bool deadlocked[MAX_PROC];
    int safe_seq[MAX_PROC];
    int seq_len = 0;
    int dl_count = detect_matrix_deadlock(&sys, deadlocked, safe_seq, &seq_len, true);

    if (dl_count > 0) {
        recover_matrix_deadlock(&sys);
    }
    return EXIT_SUCCESS;
}

static int run_graph_mode(const char *filepath) {
    GraphSystem gs;
    print_banner();
    printf("[CHE DO 2: PHAT HIEN DEADLOCK HE THONG DON CA THE - RAG/WFG ENGINE]\n");
    printf("File du lieu dau vao: %s\n\n", filepath);

    if (load_graph_file(filepath, &gs) != 0) {
        return EXIT_FAILURE;
    }
    print_graph_state(&gs);
    detect_wfg_cycles(&gs);
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "--matrix") == 0 && argc >= 3) {
        return run_matrix_mode(argv[2]);
    } else if (strcmp(argv[1], "--graph") == 0 && argc >= 3) {
        return run_graph_mode(argv[2]);
    } else if (strcmp(argv[1], "--live") == 0) {
        print_banner();
        return run_live_pthread_simulation();
    } else if (strcmp(argv[1], "--all") == 0) {
        run_matrix_mode("data/matrix_safe.txt");
        printf("\n");
        run_matrix_mode("data/matrix_deadlock.txt");
        printf("\n");
        run_graph_mode("data/graph_safe.txt");
        printf("\n");
        run_graph_mode("data/graph_deadlock_single.txt");
        printf("\n");
        run_live_pthread_simulation();
        return EXIT_SUCCESS;
    } else {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
}
