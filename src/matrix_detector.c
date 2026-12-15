#include "deadlock.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>

/* Doc dung mot dong du lieu, khong ghep cac dong thieu cot voi nhau.
 * Tra ve 1 neu doc du, 0 neu het file, -1 neu co loi. */
static int read_row(FILE *fp, int *row, int cols, int *line) {
    int c;
    for (;;) {
        c = fgetc(fp);
        if (c == EOF) return ferror(fp) ? -1 : 0;
        ++*line;
        while (c != '\n' && isspace(c)) c = fgetc(fp);
        if (c == '#') {
            while (c != '\n' && c != EOF) c = fgetc(fp);
        }
        if (c != '\n' && c != EOF) break;
    }

    for (int j = 0; j < cols; ++j) {
        if (!isdigit(c)) return -1;
        int value = 0;
        do {
            int digit = c - '0';
            if (value > (INT_MAX - digit) / 10) return -1;
            value = value * 10 + digit;
            c = fgetc(fp);
        } while (isdigit(c));
        row[j] = value;
        while (c != '\n' && isspace(c)) c = fgetc(fp);
    }
    return (c == '\n' || c == EOF) && !ferror(fp) ? 1 : -1;
}

static int read_matrix(FILE *fp, MatrixSystem *sys) {
    int line = 0;
    int dims[2];
    if (read_row(fp, dims, 2, &line) != 1 ||
        dims[0] < 1 || dims[0] > MAX_PROC || dims[1] < 1 || dims[1] > MAX_RES) {
        fprintf(stderr, "Loi kich thuoc: can num_proc (1..%d) va num_res (1..%d).\n",
                MAX_PROC, MAX_RES);
        return -1;
    }
    sys->num_proc = dims[0];
    sys->num_res = dims[1];
    if (read_row(fp, sys->available, sys->num_res, &line) != 1) {
        fprintf(stderr, "Loi Available: can %d so nguyen khong am.\n", sys->num_res);
        return -1;
    }

    for (int block = 0; block < 2; ++block) {
        int (*matrix)[MAX_RES] = block == 0 ? sys->allocation : sys->request;
        for (int i = 0; i < sys->num_proc; ++i) {
            if (read_row(fp, matrix[i], sys->num_res, &line) != 1) {
                fprintf(stderr, "Loi %s cua P%d: can %d so nguyen khong am (da doc %d dong).\n",
                        block == 0 ? "Allocation" : "Request", i, sys->num_res, line);
                return -1;
            }
        }
    }
    if (read_row(fp, dims, 2, &line) != 0) {
        fprintf(stderr, "Loi doc hoac du du lieu sau Request tai dong %d.\n", line);
        return -1;
    }
    return 0;
}

int load_matrix_file(const char *filepath, MatrixSystem *sys) {
    if (!filepath || !sys) {
        fprintf(stderr, "Loi: thieu duong dan hoac cau truc MatrixSystem.\n");
        return -1;
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        perror(filepath);
        return -1;
    }
    MatrixSystem input = {0};
    int result = read_matrix(fp, &input);
    fclose(fp);
    if (result == 0) *sys = input;
    return result;
}

void print_matrix_state(const MatrixSystem *sys) {
    printf("=== TRANG THAI HE THONG (%d tien trinh, %d loai tai nguyen) ===\n",
           sys->num_proc, sys->num_res);
    printf("Available: [ ");
    int largest = 0;
    for (int j = 0; j < sys->num_res; ++j) {
        printf("R%d=%d ", j, sys->available[j]);
        for (int i = 0; i < sys->num_proc; ++i) {
            if (sys->allocation[i][j] > largest) largest = sys->allocation[i][j];
            if (sys->request[i][j] > largest) largest = sys->request[i][j];
        }
    }
    puts("]\n");
    int width = 4;
    while (largest >= 1000) {
        ++width;
        largest /= 10;
    }
    int span = width * sys->num_res;
    if (span < 10) span = 10;
    printf("Tien trinh | %*s | %*s\n", span, "Allocation", span, "Request");
    for (int i = -1; i < sys->num_proc; ++i) {
        if (i < 0) printf("          ");
        else printf("P%-9d", i);
        for (int block = 0; block < 2; ++block) {
            printf(" | %*s", span - width * sys->num_res, "");
            for (int j = 0; j < sys->num_res; ++j) {
                if (i < 0) {
                    char label[16];
                    snprintf(label, sizeof label, "R%d", j);
                    printf("%*s", width, label);
                } else {
                    printf("%*d", width, block == 0 ? sys->allocation[i][j] : sys->request[i][j]);
                }
            }
        }
        putchar('\n');
    }
}

static void print_sequence(const int *seq, int len) {
    if (len == 0) printf("(rong)");
    for (int k = 0; k < len; ++k) printf("%sP%d", k ? " -> " : "", seq[k]);
    putchar('\n');
}

int detect_matrix_deadlock(const MatrixSystem *sys,
                           bool deadlocked_out[MAX_PROC],
                           int safe_seq_out[MAX_PROC],
                           int *seq_len,
                           bool verbose) {
    long long work[MAX_RES];
    bool finish[MAX_PROC];
    *seq_len = 0;
    for (int j = 0; j < sys->num_res; ++j) work[j] = sys->available[j];
    for (int i = 0; i < sys->num_proc; ++i) {
        finish[i] = true;
        for (int j = 0; j < sys->num_res; ++j) {
            if (sys->allocation[i][j] || sys->request[i][j]) {
                finish[i] = false;
                break;
            }
        }
        if (finish[i]) {
            safe_seq_out[(*seq_len)++] = i;
            if (verbose) printf("[Khoi tao] P%d khong giu va khong yeu cau tai nguyen.\n", i);
        }
    }

    int step = 0;
    bool progress;
    do {
        progress = false;
        for (int i = 0; i < sys->num_proc; ++i) {
            if (finish[i]) continue;
            int j = 0;
            while (j < sys->num_res && sys->request[i][j] <= work[j]) ++j;
            if (j < sys->num_res) continue;

            finish[i] = true;
            progress = true;
            safe_seq_out[(*seq_len)++] = i;
            if (verbose) printf("[Buoc %d] P%d hoan thanh, Work moi: [ ", ++step, i);
            for (j = 0; j < sys->num_res; ++j) {
                work[j] += sys->allocation[i][j];
                if (verbose) printf("%lld ", work[j]);
            }
            if (verbose) puts("]");
        }
    } while (progress);

    int count = sys->num_proc - *seq_len;
    for (int i = 0; i < sys->num_proc; ++i) deadlocked_out[i] = !finish[i];
    if (!verbose) return count;
    if (count == 0) {
        puts("=> TRANG THAI: AN TOAN (NO DEADLOCK DETECTED)!");
        printf("=> Chuoi thu tu hoan thanh hop le: ");
        print_sequence(safe_seq_out, *seq_len);
    } else {
        puts("=> CANH BAO: PHAT HIEN DEADLOCK TREN HE THONG!");
        printf("=> Danh sach tien trinh bi Deadlock: { ");
        for (int i = 0; i < sys->num_proc; ++i) {
            if (!finish[i]) printf("P%d ", i);
        }
        puts("}");
        for (int i = 0; i < sys->num_proc; ++i) {
            if (finish[i]) continue;
            printf("   P%d thieu:", i);
            for (int j = 0; j < sys->num_res; ++j) {
                long long deficit = sys->request[i][j] - work[j];
                if (deficit > 0) printf(" R%d=%lld", j, deficit);
            }
            putchar('\n');
        }
    }
    return count;
}

void recover_matrix_deadlock(MatrixSystem *sys) {
    bool deadlocked[MAX_PROC], cancelled[MAX_PROC] = {false};
    int safe_seq[MAX_PROC], seq_len;
    int round = 0;
    while (detect_matrix_deadlock(sys, deadlocked, safe_seq, &seq_len, false) > 0) {
        int victim = -1;
        long long min_held = LLONG_MAX;
        for (int i = 0; i < sys->num_proc; ++i) {
            if (!deadlocked[i]) continue;
            long long held = 0;
            for (int j = 0; j < sys->num_res; ++j) held += sys->allocation[i][j];
            if (held > 0 && held < min_held) {
                victim = i;
                min_held = held;
            }
        }
        if (victim < 0) {
            fprintf(stderr, "Khong the khoi phuc: khong co tien trinh bi ket dang giu tai nguyen.\n");
            return;
        }
        /* Kiem tra ca vector truoc khi thay doi trang thai. */
        for (int j = 0; j < sys->num_res; ++j) {
            if (sys->available[j] > INT_MAX - sys->allocation[victim][j]) {
                fprintf(stderr, "Khong the khoi phuc: Available[R%d] se vuot INT_MAX.\n", j);
                return;
            }
        }
        printf("[Recovery Vong %d] Chon Victim: P%d (giu %lld don vi)\n",
               ++round, victim, min_held);
        cancelled[victim] = true;
        for (int j = 0; j < sys->num_res; ++j) {
            sys->available[j] += sys->allocation[victim][j];
            sys->allocation[victim][j] = 0;
            sys->request[victim][j] = 0;
        }
    }

    /* Detector xep cac dong da xoa vao nhom khoi tao. Bo qua cac nan nhan. */
    int remaining = 0;
    for (int k = 0; k < seq_len; ++k) {
        if (!cancelled[safe_seq[k]]) safe_seq[remaining++] = safe_seq[k];
    }
    printf("=> KHOI PHUC THANH CONG sau %d vong thu hoi!\n", round);
    printf("=> Chuoi tien trinh con lai hoan thanh an toan: ");
    print_sequence(safe_seq, remaining);
}
