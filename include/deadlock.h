#ifndef DEADLOCK_H
#define DEADLOCK_H

#include <stdbool.h>

#define MAX_PROC    20
#define MAX_RES     20
#define MAX_THREADS 10
#define MAX_LOCKS   10

/*
 * Cau truc du lieu cho he thong da ca the tai nguyen (Multiple-Instance)
 * Su dung thuat toan ma tran phat hien Deadlock cua Coffman / Silberschatz
 */
typedef struct {
    int num_proc;                       /* So luong tien trinh (n) */
    int num_res;                        /* So luong loai tai nguyen (m) */
    int available[MAX_RES];             /* Vector tai nguyen dang roi */
    int allocation[MAX_PROC][MAX_RES];  /* Ma tran tai nguyen dang giu */
    int request[MAX_PROC][MAX_RES];     /* Ma tran tai nguyen dang yeu cau */
} MatrixSystem;

/*
 * Cau truc du lieu cho Do thi Cap phat Tai nguyen (RAG) va Do thi Cho (WFG)
 * Ap dung cho he thong don ca the (Single-Instance per Resource Type)
 */
typedef struct {
    int num_proc;                       /* So luong tien trinh P0..Pn-1 */
    int num_res;                        /* So luong tai nguyen R0..Rm-1 */
    int req_edge[MAX_PROC][MAX_RES];    /* P_i -> R_j (P_i dang cho R_j) */
    int alloc_edge[MAX_RES][MAX_PROC];  /* R_j -> P_k (R_j dang cap cho P_k) */
    int wfg[MAX_PROC][MAX_PROC];        /* Canh P_i -> P_k trong Wait-For Graph */
    int wfg_res[MAX_PROC][MAX_PROC];    /* Tai nguyen trung gian R_j gay ra cho */
} GraphSystem;

/* --- Module 1: Matrix Deadlock Detector (matrix_detector.c) --- */
int  load_matrix_file(const char *filepath, MatrixSystem *sys);
void print_matrix_state(const MatrixSystem *sys);
int  detect_matrix_deadlock(const MatrixSystem *sys,
                            bool deadlocked_out[MAX_PROC],
                            int safe_seq_out[MAX_PROC],
                            int *seq_len,
                            bool verbose);
void recover_matrix_deadlock(MatrixSystem *sys);

/* --- Module 2: Graph RAG/WFG Detector (graph_detector.c) --- */
int  load_graph_file(const char *filepath, GraphSystem *gs);
void build_wait_for_graph(GraphSystem *gs);
void print_graph_state(const GraphSystem *gs);
int  detect_wfg_cycles(const GraphSystem *gs);

/* --- Module 3: Live POSIX Pthread Monitor (pthread_monitor.c) --- */
int  run_live_pthread_simulation(void);

#endif /* DEADLOCK_H */
