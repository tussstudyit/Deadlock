/*
 * File: src/graph_detector.c
 * Module 2: Phat hien Deadlock tren Do thi Cap phat Tai nguyen (RAG)
 *           va Do thi Cho (WFG) su dung thuat toan DFS 3 mau
 * De tai 13: Deadlock Detection (NetBSD / POSIX C)
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "deadlock.h"

#define COLOR_WHITE 0 /* Chua tham */
#define COLOR_GRAY  1 /* Dang nam tren ngan xep de quy (Active path) */
#define COLOR_BLACK 2 /* Da duyet xong hoan toan */

static char *skip_leading_ws(char *s) {
    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    return s;
}

int load_graph_file(const char *filepath, GraphSystem *gs) {
    if (filepath == NULL || gs == NULL) {
        fprintf(stderr, "Loi: Tham so dau vao khong hop le.\n");
        return -1;
    }

    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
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
    int header_read = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *p = skip_leading_ws(line);
        if (*p == '\0' || *p == '#') {
            continue;
        }

        if (!header_read) {
            int n = 0, m = 0;
            if (sscanf(p, "%d %d", &n, &m) != 2 ||
                n <= 0 || n > MAX_PROC ||
                m <= 0 || m > MAX_RES) {
                fprintf(stderr, "Loi: So tien trinh/tai nguyen khong hop le (toi da %d x %d).\n",
                        MAX_PROC, MAX_RES);
                fclose(fp);
                return -1;
            }
            gs->num_proc = n;
            gs->num_res = m;
            header_read = 1;
            continue;
        }

        char cmd[32];
        int a = 0, b = 0;
        if (sscanf(p, "%31s %d %d", cmd, &a, &b) != 3) {
            fprintf(stderr, "Loi cu phap trong file do thi: %s", p);
            fclose(fp);
            return -1;
        }

        if (strcmp(cmd, "REQ") == 0) {
            if (a < 0 || a >= gs->num_proc || b < 0 || b >= gs->num_res) {
                fprintf(stderr, "Loi: Canh REQ %d %d vuot gioi han.\n", a, b);
                fclose(fp);
                return -1;
            }
            gs->req_edge[a][b] = 1;
        } else if (strcmp(cmd, "ALLOC") == 0) {
            if (a < 0 || a >= gs->num_res || b < 0 || b >= gs->num_proc) {
                fprintf(stderr, "Loi: Canh ALLOC %d %d vuot gioi han.\n", a, b);
                fclose(fp);
                return -1;
            }
            gs->alloc_edge[a][b] = 1;
        } else {
            fprintf(stderr, "Loi: Tu khoa khong xac dinh '%s' trong file do thi.\n", cmd);
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);

    if (!header_read) {
        fprintf(stderr, "Loi: File do thi rong hoac thieu thong tin kich thuoc.\n");
        return -1;
    }

    build_wait_for_graph(gs);
    return 0;
}

void build_wait_for_graph(GraphSystem *gs) {
    if (gs == NULL) {
        return;
    }

    for (int i = 0; i < MAX_PROC; i++) {
        for (int k = 0; k < MAX_PROC; k++) {
            gs->wfg[i][k] = 0;
            gs->wfg_res[i][k] = -1;
        }
    }

    /* Rut gon RAG -> WFG: P_i -> R_j va R_j -> P_k (i != k) => P_i -> P_k */
    for (int i = 0; i < gs->num_proc; i++) {
        for (int j = 0; j < gs->num_res; j++) {
            if (gs->req_edge[i][j] == 1) {
                for (int k = 0; k < gs->num_proc; k++) {
                    if (i != k && gs->alloc_edge[j][k] == 1) {
                        gs->wfg[i][k] = 1;
                        gs->wfg_res[i][k] = j;
                    }
                }
            }
        }
    }
}

void print_graph_state(const GraphSystem *gs) {
    if (gs == NULL) {
        return;
    }

    printf("Thong so he thong: %d tien trinh (P0..P%d), %d tai nguyen don ca the (R0..R%d)\n\n",
           gs->num_proc, gs->num_proc - 1, gs->num_res, gs->num_res - 1);

    printf("1) Do thi Cap phat Tai nguyen (RAG):\n");
    printf("   - Canh cap phat (R_j --> P_k):\n");
    int alloc_count = 0;
    for (int j = 0; j < gs->num_res; j++) {
        for (int k = 0; k < gs->num_proc; k++) {
            if (gs->alloc_edge[j][k] == 1) {
                printf("     R%d --> P%d\n", j, k);
                alloc_count++;
            }
        }
    }
    if (alloc_count == 0) {
        printf("     (Khong co)\n");
    }

    printf("   - Canh yeu cau (P_i --> R_j):\n");
    int req_count = 0;
    for (int i = 0; i < gs->num_proc; i++) {
        for (int j = 0; j < gs->num_res; j++) {
            if (gs->req_edge[i][j] == 1) {
                printf("     P%d --> R%d\n", i, j);
                req_count++;
            }
        }
    }
    if (req_count == 0) {
        printf("     (Khong co)\n");
    }

    printf("\n2) Do thi Cho (Wait-For Graph - WFG):\n");
    int wfg_count = 0;
    for (int i = 0; i < gs->num_proc; i++) {
        for (int k = 0; k < gs->num_proc; k++) {
            if (gs->wfg[i][k] == 1) {
                printf("     P%d ---> P%d  (qua tai nguyen trung gian R%d)\n",
                       i, k, gs->wfg_res[i][k]);
                wfg_count++;
            }
        }
    }
    if (wfg_count == 0) {
        printf("     (Khong co canh cho)\n");
    }
    printf("\n");
}

static void print_detected_cycle(const GraphSystem *gs,
                                 const int path_stack[MAX_PROC],
                                 int start_idx,
                                 int end_idx,
                                 int target_v,
                                 int cycle_id) {
    printf("  [Chu trinh Deadlock #%d]\n", cycle_id);

    printf("    + Tren WFG: ");
    for (int idx = start_idx; idx <= end_idx; idx++) {
        printf("P%d -> ", path_stack[idx]);
    }
    printf("P%d\n", target_v);

    printf("    + Tren RAG: ");
    for (int idx = start_idx; idx <= end_idx; idx++) {
        int cur = path_stack[idx];
        int nxt = (idx == end_idx) ? target_v : path_stack[idx + 1];
        int res = gs->wfg_res[cur][nxt];
        if (res >= 0) {
            printf("P%d --(cho R%d)--> ", cur, res);
        } else {
            printf("P%d --> ", cur);
        }
    }
    printf("P%d\n", target_v);
}

static void dfs_wfg(const GraphSystem *gs,
                    int u,
                    int color[MAX_PROC],
                    int path_stack[MAX_PROC],
                    int depth,
                    int *cycle_count) {
    color[u] = COLOR_GRAY;
    path_stack[depth] = u;

    for (int v = 0; v < gs->num_proc; v++) {
        if (gs->wfg[u][v] != 1) {
            continue;
        }

        if (color[v] == COLOR_GRAY) {
            /* Back-edge: dinh v dang nam tren ngan xep de quy -> Chu trinh that */
            int start_idx = -1;
            for (int idx = 0; idx <= depth; idx++) {
                if (path_stack[idx] == v) {
                    start_idx = idx;
                    break;
                }
            }
            if (start_idx != -1) {
                (*cycle_count)++;
                print_detected_cycle(gs, path_stack, start_idx, depth, v, *cycle_count);
            }
        } else if (color[v] == COLOR_WHITE) {
            dfs_wfg(gs, v, color, path_stack, depth + 1, cycle_count);
        }
        /* color[v] == COLOR_BLACK: Cross-edge / Forward-edge tren DAG -> Bo qua */
    }

    color[u] = COLOR_BLACK;
}

int detect_wfg_cycles(const GraphSystem *gs) {
    if (gs == NULL) {
        return 0;
    }

    int color[MAX_PROC];
    int path_stack[MAX_PROC];
    int cycle_count = 0;

    for (int i = 0; i < MAX_PROC; i++) {
        color[i] = COLOR_WHITE;
        path_stack[i] = -1;
    }

    printf("Bat dau quet chu trinh tren WFG bang thuat toan DFS 3 mau...\n");
    for (int i = 0; i < gs->num_proc; i++) {
        if (color[i] == COLOR_WHITE) {
            dfs_wfg(gs, i, color, path_stack, 0, &cycle_count);
        }
    }

    if (cycle_count == 0) {
        printf("=> TRANG THAI: AN TOAN (KHONG CO CHU TRINH TRONG WFG -> NO DEADLOCK)!\n");
    } else {
        printf("=> CANH BAO: PHAT HIEN %d CHU TRINH CHO VONG TRON (DEADLOCK DETECTED)!\n",
               cycle_count);
    }

    return cycle_count;
}
