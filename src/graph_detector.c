/*
 * File: src/graph_detector.c
 * Module 2 (Thanh vien 3 phu trach):
 * Xay dung Do thi Cap phat Tai nguyen (RAG), rut gon sang Do thi Cho (WFG),
 * va phat hien chu trinh co huong bang thuat toan DFS 3 mau (White/Gray/Black).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "deadlock.h"

typedef enum {
    COLOR_WHITE = 0, /* Chua tham */
    COLOR_GRAY  = 1, /* Dang nam trong ngan xep de quy DFS (Active path) */
    COLOR_BLACK = 2  /* Da tham xong toan bo nhanh con */
} NodeColor;

static int next_graph_line(FILE *fp, char *buf, size_t size) {
    while (fgets(buf, (int)size, fp) != NULL) {
        char *p = buf;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '\0' || *p == '#') continue;
        return 1;
    }
    return 0;
}

int load_graph_file(const char *filepath, GraphSystem *gs) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror("Loi mo file do thi");
        return -1;
    }

    memset(gs, 0, sizeof(GraphSystem));
    for (int i = 0; i < MAX_PROC; i++) {
        for (int k = 0; k < MAX_PROC; k++) {
            gs->wfg_res[i][k] = -1;
        }
    }

    char line[256];
    if (!next_graph_line(fp, line, sizeof(line)) ||
        sscanf(line, "%d %d", &gs->num_proc, &gs->num_res) != 2) {
        fprintf(stderr, "Loi dinh dang: Khong doc duoc n va m tu %s\n", filepath);
        fclose(fp);
        return -1;
    }

    while (next_graph_line(fp, line, sizeof(line))) {
        char type[32];
        int a = -1, b = -1;
        if (sscanf(line, "%31s %d %d", type, &a, &b) == 3) {
            if (strcmp(type, "REQ") == 0) {
                /* Canh yeu cau: P_a -> R_b */
                if (a >= 0 && a < gs->num_proc && b >= 0 && b < gs->num_res) {
                    gs->req_edge[a][b] = 1;
                }
            } else if (strcmp(type, "ALLOC") == 0) {
                /* Canh cap phat: R_a -> P_b */
                if (a >= 0 && a < gs->num_res && b >= 0 && b < gs->num_proc) {
                    gs->alloc_edge[a][b] = 1;
                }
            }
        }
    }

    fclose(fp);
    build_wait_for_graph(gs);
    return 0;
}

void build_wait_for_graph(GraphSystem *gs) {
    for (int i = 0; i < gs->num_proc; i++) {
        for (int k = 0; k < gs->num_proc; k++) {
            gs->wfg[i][k] = 0;
            gs->wfg_res[i][k] = -1;
        }
    }

    /*
     * Quy tac rut gon RAG sang WFG:
     * Neu P_i yeu cau R_j (P_i -> R_j) va R_j dang duoc giu boi P_k (R_j -> P_k, i != k)
     * thi tao canh co huong P_i -> P_k trong Wait-For Graph.
     */
    for (int i = 0; i < gs->num_proc; i++) {
        for (int j = 0; j < gs->num_res; j++) {
            if (gs->req_edge[i][j]) {
                for (int k = 0; k < gs->num_proc; k++) {
                    if (i != k && gs->alloc_edge[j][k]) {
                        gs->wfg[i][k] = 1;
                        gs->wfg_res[i][k] = j;
                    }
                }
            }
        }
    }
}

void print_graph_state(const GraphSystem *gs) {
    printf("----------------------------------------------------------------------\n");
    printf("DO THI CAP PHAT TAI NGUYEN (RAG) & DO THI CHO (WFG) (n=%d, m=%d)\n",
           gs->num_proc, gs->num_res);
    printf("----------------------------------------------------------------------\n");

    printf("1. Danh sach canh trong Resource Allocation Graph (RAG):\n");
    for (int j = 0; j < gs->num_res; j++) {
        for (int k = 0; k < gs->num_proc; k++) {
            if (gs->alloc_edge[j][k]) {
                printf("   [Cap phat] R%d --> P%d (P%d dang giu R%d)\n", j, k, k, j);
            }
        }
    }
    for (int i = 0; i < gs->num_proc; i++) {
        for (int j = 0; j < gs->num_res; j++) {
            if (gs->req_edge[i][j]) {
                printf("   [Yeu cau ] P%d --> R%d (P%d dang cho R%d)\n", i, j, i, j);
            }
        }
    }

    printf("\n2. Do thi cho rut gon Wait-For Graph (WFG: P_i -> P_k):\n");
    int edge_count = 0;
    for (int i = 0; i < gs->num_proc; i++) {
        for (int k = 0; k < gs->num_proc; k++) {
            if (gs->wfg[i][k]) {
                printf("   P%d ---> P%d  (vi P%d cho tai nguyen R%d do P%d nam giu)\n",
                       i, k, i, gs->wfg_res[i][k], k);
                edge_count++;
            }
        }
    }
    if (edge_count == 0) {
        printf("   (Khong co canh cho nao trong WFG)\n");
    }
    printf("----------------------------------------------------------------------\n");
}

static void dfs_find_cycle(const GraphSystem *gs,
                           int u,
                           NodeColor color[MAX_PROC],
                           int path_stack[MAX_PROC],
                           int depth,
                           int *cycle_count) {
    color[u] = COLOR_GRAY;
    path_stack[depth] = u;

    for (int v = 0; v < gs->num_proc; v++) {
        if (!gs->wfg[u][v]) continue;

        if (color[v] == COLOR_GRAY) {
            /* Phat hien Back-Edge u -> v tren ngan xep DFS -> Chu trinh Deadlock! */
            (*cycle_count)++;
            int start_idx = 0;
            for (int idx = 0; idx <= depth; idx++) {
                if (path_stack[idx] == v) {
                    start_idx = idx;
                    break;
                }
            }

            printf("  [Chu trinh Deadlock #%d]\n", *cycle_count);
            printf("    + Tren WFG: ");
            for (int idx = start_idx; idx <= depth; idx++) {
                printf("P%d -> ", path_stack[idx]);
            }
            printf("P%d\n", v);

            printf("    + Tren RAG: ");
            for (int idx = start_idx; idx <= depth; idx++) {
                int curr_p = path_stack[idx];
                int next_p = (idx < depth) ? path_stack[idx + 1] : v;
                int r_id = gs->wfg_res[curr_p][next_p];
                printf("P%d --(cho R%d)--> ", curr_p, r_id);
            }
            printf("P%d\n", v);
        } else if (color[v] == COLOR_WHITE) {
            dfs_find_cycle(gs, v, color, path_stack, depth + 1, cycle_count);
        }
    }

    color[u] = COLOR_BLACK;
}

int detect_wfg_cycles(const GraphSystem *gs) {
    NodeColor color[MAX_PROC];
    int path_stack[MAX_PROC];
    int cycle_count = 0;

    for (int i = 0; i < gs->num_proc; i++) {
        color[i] = COLOR_WHITE;
    }

    printf("\n>>> BAT DAU THUAT TOAN DFS 3 MAU TIM CHU TRINH TREN WFG <<<\n");
    for (int i = 0; i < gs->num_proc; i++) {
        if (color[i] == COLOR_WHITE) {
            dfs_find_cycle(gs, i, color, path_stack, 0, &cycle_count);
        }
    }

    printf("\n>>> KET QUA PHAN TICH DO THI WFG <<<\n");
    if (cycle_count == 0) {
        printf("=> TRANG THAI: AN TOAN (KHONG CO CHU TRINH TRONG WFG -> NO DEADLOCK)!\n");
    } else {
        printf("=> CANH BAO: PHAT HIEN %d CHU TRINH CHO VONG TRON (DEADLOCK DETECTED)!\n",
               cycle_count);
    }
    return cycle_count;
}
