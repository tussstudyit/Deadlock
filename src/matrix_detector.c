/*
 * File: src/matrix_detector.c
 * Module 1 (Thanh vien 2 phu trach):
 * Phat hien Deadlock cho he thong Da ca the tai nguyen (Multiple-Instance)
 * bang thuat toan Ma tran Coffman / Silberschatz va khoi phuc (Recovery).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "deadlock.h"

/* Doc dong tiep theo bo qua dong trong va dong chu thich '#' */
static int next_data_line(FILE *fp, char *buf, size_t size) {
    while (fgets(buf, (int)size, fp) != NULL) {
        char *p = buf;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '\0' || *p == '#') continue;
        return 1;
    }
    return 0;
}

int load_matrix_file(const char *filepath, MatrixSystem *sys) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror("Loi mo file ma tran");
        return -1;
    }

    char line[512];
    memset(sys, 0, sizeof(MatrixSystem));

    /* 1. Doc so luong tien trinh (n) va so loai tai nguyen (m) */
    if (!next_data_line(fp, line, sizeof(line)) ||
        sscanf(line, "%d %d", &sys->num_proc, &sys->num_res) != 2) {
        fprintf(stderr, "Loi dinh dang: Khong doc duoc n va m tu %s\n", filepath);
        fclose(fp);
        return -1;
    }

    if (sys->num_proc <= 0 || sys->num_proc > MAX_PROC ||
        sys->num_res <= 0 || sys->num_res > MAX_RES) {
        fprintf(stderr, "Loi gioi han: n=%d, m=%d vuot qua MAX (%d)\n",
                sys->num_proc, sys->num_res, MAX_PROC);
        fclose(fp);
        return -1;
    }

    /* 2. Doc vector Available (1 x m) */
    if (!next_data_line(fp, line, sizeof(line))) {
        fprintf(stderr, "Loi dinh dang: Thieu vector Available\n");
        fclose(fp);
        return -1;
    }
    char *tok = strtok(line, " \t\r\n");
    for (int j = 0; j < sys->num_res; j++) {
        if (!tok) {
            fprintf(stderr, "Loi dinh dang: Thieu phan tu Available[%d]\n", j);
            fclose(fp);
            return -1;
        }
        sys->available[j] = atoi(tok);
        tok = strtok(NULL, " \t\r\n");
    }

    /* 3. Doc ma tran Allocation (n x m) */
    for (int i = 0; i < sys->num_proc; i++) {
        if (!next_data_line(fp, line, sizeof(line))) {
            fprintf(stderr, "Loi dinh dang: Thieu dong Allocation cua P%d\n", i);
            fclose(fp);
            return -1;
        }
        tok = strtok(line, " \t\r\n");
        for (int j = 0; j < sys->num_res; j++) {
            if (!tok) {
                fprintf(stderr, "Loi: Thieu Allocation[%d][%d]\n", i, j);
                fclose(fp);
                return -1;
            }
            sys->allocation[i][j] = atoi(tok);
            tok = strtok(NULL, " \t\r\n");
        }
    }

    /* 4. Doc ma tran Request (n x m) */
    for (int i = 0; i < sys->num_proc; i++) {
        if (!next_data_line(fp, line, sizeof(line))) {
            fprintf(stderr, "Loi dinh dang: Thieu dong Request cua P%d\n", i);
            fclose(fp);
            return -1;
        }
        tok = strtok(line, " \t\r\n");
        for (int j = 0; j < sys->num_res; j++) {
            if (!tok) {
                fprintf(stderr, "Loi: Thieu Request[%d][%d]\n", i, j);
                fclose(fp);
                return -1;
            }
            sys->request[i][j] = atoi(tok);
            tok = strtok(NULL, " \t\r\n");
        }
    }

    fclose(fp);
    return 0;
}

void print_matrix_state(const MatrixSystem *sys) {
    printf("----------------------------------------------------------------------\n");
    printf("TRANG THAI HE THONG DA CA THE (So tien trinh n=%d, Loai tai nguyen m=%d)\n",
           sys->num_proc, sys->num_res);
    printf("----------------------------------------------------------------------\n");

    printf("Vector Available (Tai nguyen roi): [ ");
    for (int j = 0; j < sys->num_res; j++) {
        printf("R%d=%d ", j, sys->available[j]);
    }
    printf("]\n\n");

    printf("Tien trinh | Ma tran Allocation (Dang giu) | Ma tran Request (Dang yeu cau)\n");
    printf("-----------+-------------------------------+-------------------------------\n");
    for (int i = 0; i < sys->num_proc; i++) {
        printf("    P%-5d |   ", i);
        for (int j = 0; j < sys->num_res; j++) {
            printf("%3d ", sys->allocation[i][j]);
        }
        for (int k = sys->num_res; k < 6; k++) printf("    ");
        printf("    |   ");
        for (int j = 0; j < sys->num_res; j++) {
            printf("%3d ", sys->request[i][j]);
        }
        printf("\n");
    }
    printf("----------------------------------------------------------------------\n");
}

int detect_matrix_deadlock(const MatrixSystem *sys,
                           bool deadlocked_out[MAX_PROC],
                           int safe_seq_out[MAX_PROC],
                           int *seq_len,
                           bool verbose) {
    int work[MAX_RES];
    bool finish[MAX_PROC];
    int step = 0;
    *seq_len = 0;

    /* Buoc 1: Khoi tao Work = Available */
    for (int j = 0; j < sys->num_res; j++) {
        work[j] = sys->available[j];
    }

    /*
     * Khoi tao Finish[i]:
     * Theo thuat toan Silberschatz: Neu Allocation[i] == 0 va Request[i] == 0
     * thi Finish[i] = true; nguoc lai Finish[i] = false.
     */
    for (int i = 0; i < sys->num_proc; i++) {
        bool has_alloc = false;
        bool has_req = false;
        for (int j = 0; j < sys->num_res; j++) {
            if (sys->allocation[i][j] > 0) has_alloc = true;
            if (sys->request[i][j] > 0) has_req = true;
        }
        if (!has_alloc && !has_req) {
            finish[i] = true;
            safe_seq_out[(*seq_len)++] = i;
            if (verbose) {
                printf("[Khoi tao] Tien trinh P%d khong giu va khong yeu cau tai nguyen -> Finish[P%d] = true\n", i, i);
            }
        } else {
            finish[i] = false;
        }
    }

    if (verbose) {
        printf("\n>>> BAT DAU THUAT TOAN MA TRAN PHAT HIEN DEADLOCK <<<\n");
    }

    /* Buoc 2 & 3: Tim P_i co Finish[i] == false va Request[i] <= Work */
    bool progress = true;
    while (progress) {
        progress = false;
        for (int i = 0; i < sys->num_proc; i++) {
            if (!finish[i]) {
                bool can_satisfy = true;
                for (int j = 0; j < sys->num_res; j++) {
                    if (sys->request[i][j] > work[j]) {
                        can_satisfy = false;
                        break;
                    }
                }

                if (can_satisfy) {
                    step++;
                    if (verbose) {
                        printf("  [Buoc %d] P%d thoa man Request[P%d] <= Work. Cap phat va thu hoi Allocation[P%d].\n",
                               step, i, i, i);
                        printf("           Work: [ ");
                        for (int j = 0; j < sys->num_res; j++) printf("%d ", work[j]);
                        printf("] + Alloc[P%d] -> Work moi: [ ", i);
                    }
                    for (int j = 0; j < sys->num_res; j++) {
                        work[j] += sys->allocation[i][j];
                        if (verbose) printf("%d ", work[j]);
                    }
                    if (verbose) printf("]\n");

                    finish[i] = true;
                    safe_seq_out[(*seq_len)++] = i;
                    progress = true;
                }
            }
        }
    }

    /* Buoc 4: Kiem tra cac tien trinh co Finish[i] == false */
    int deadlock_count = 0;
    for (int i = 0; i < sys->num_proc; i++) {
        if (!finish[i]) {
            deadlocked_out[i] = true;
            deadlock_count++;
        } else {
            deadlocked_out[i] = false;
        }
    }

    if (verbose) {
        printf("\n>>> KET QUA PHAN TICH MA TRAN <<<\n");
        if (deadlock_count == 0) {
            printf("=> TRANG THAI: AN TOAN (NO DEADLOCK DETECTED)!\n");
            printf("=> Chuoi thu tu hoan thanh hop le: ");
            for (int k = 0; k < *seq_len; k++) {
                printf("P%d%s", safe_seq_out[k], (k == *seq_len - 1) ? "\n" : " -> ");
            }
        } else {
            printf("=> CANH BAO: PHAT HIEN DEADLOCK TREN HE THONG!\n");
            printf("=> So luong tien trinh bi be tac: %d / %d\n", deadlock_count, sys->num_proc);
            printf("=> Danh sach tien trinh bi Deadlock: { ");
            for (int i = 0; i < sys->num_proc; i++) {
                if (deadlocked_out[i]) printf("P%d ", i);
            }
            printf("}\n");
            for (int i = 0; i < sys->num_proc; i++) {
                if (deadlocked_out[i]) {
                    printf("   - P%d dang cho them: [ ", i);
                    for (int j = 0; j < sys->num_res; j++) {
                        int deficit = sys->request[i][j] - work[j];
                        printf("R%d:%d(thieu %d) ", j, sys->request[i][j], deficit > 0 ? deficit : 0);
                    }
                    printf("]\n");
                }
            }
        }
    }

    return deadlock_count;
}

void recover_matrix_deadlock(MatrixSystem *sys) {
    bool deadlocked[MAX_PROC];
    int safe_seq[MAX_PROC];
    int seq_len = 0;
    int round = 0;

    printf("\n======================================================================\n");
    printf("KICH HOAT CO CHE KHOI PHUC SAU DEADLOCK (DEADLOCK RECOVERY ENGINE)\n");
    printf("Chien luoc: Thu hoi tai nguyen bang huy tien trinh nan nhan (Victim)\n");
    printf("======================================================================\n");

    while (detect_matrix_deadlock(sys, deadlocked, safe_seq, &seq_len, false) > 0) {
        round++;
        /* Chon tien trinh nan nhan (Victim) trong tap deadlocked:
         * Chon tien trinh giu it tai nguyen nhat (nhung > 0) de giam thiet hai rollback,
         * hoac chon tien trinh dau tien trong tap deadlocked.
         */
        int victim = -1;
        int min_held = 999999;
        for (int i = 0; i < sys->num_proc; i++) {
            if (deadlocked[i]) {
                int held = 0;
                for (int j = 0; j < sys->num_res; j++) held += sys->allocation[i][j];
                if (held > 0 && held < min_held) {
                    min_held = held;
                    victim = i;
                }
            }
        }
        if (victim == -1) {
            for (int i = 0; i < sys->num_proc; i++) {
                if (deadlocked[i]) { victim = i; break; }
            }
        }

        printf("[Recovery Vong %d] Chon Victim: P%d (Dang giu %d don vi tai nguyen).\n",
               round, victim, min_held);
        printf("  -> Huy P%d, thu hoi Allocation[P%d] tra ve Available: [ ", victim, victim);
        for (int j = 0; j < sys->num_res; j++) {
            sys->available[j] += sys->allocation[victim][j];
            sys->allocation[victim][j] = 0;
            sys->request[victim][j] = 0;
            printf("R%d=%d ", j, sys->available[j]);
        }
        printf("]\n");
    }

    printf("=> KHOI PHUC THANH CONG sau %d vong thu hoi!\n", round);
    printf("=> Chuoi tien trinh con lai hoan thanh an toan: ");
    for (int k = 0; k < seq_len; k++) {
        printf("P%d%s", safe_seq[k], (k == seq_len - 1) ? "\n" : " -> ");
    }
    printf("======================================================================\n");
}
