/*
 * File: src/pthread_monitor.c
 * Module 3 (Thanh vien 1 phu trach):
 * Mo phong va phat hien Deadlock thoi gian thuc giua cac luong POSIX (pthread)
 * tranh chap khoa pthread_mutex_t bang bang theo doi Lock Registry va Watcher Daemon.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "deadlock.h"

#define NUM_LIVE_THREADS 3
#define NUM_LIVE_MUTEXES 3

typedef struct {
    pthread_mutex_t mutex;
    const char     *name;
    int             owner_tid; /* -1 neu chua co luong nao giu */
} TrackedMutex;

static TrackedMutex g_locks[NUM_LIVE_MUTEXES];
static const char  *g_thread_names[NUM_LIVE_THREADS] = {
    "T0 (DB-Worker)",
    "T1 (Cache-Worker)",
    "T2 (Logger-Worker)"
};

/* Bang trang thai cho khoa va co yeu cau rollback duoc bao ve boi reg_lock */
static pthread_mutex_t g_reg_lock = PTHREAD_MUTEX_INITIALIZER;
static int             g_waiting_lock[NUM_LIVE_THREADS]; /* -1 neu khong cho */
static volatile int    g_abort_flag[NUM_LIVE_THREADS];   /* 1 neu bi chon lam Victim */
static volatile int    g_finished_count = 0;

static void init_lock_registry(void) {
    static const char *lock_names[NUM_LIVE_MUTEXES] = {
        "M0 (DB_MUTEX)",
        "M1 (CACHE_MUTEX)",
        "M2 (LOG_MUTEX)"
    };
    for (int j = 0; j < NUM_LIVE_MUTEXES; j++) {
        pthread_mutex_init(&g_locks[j].mutex, NULL);
        g_locks[j].name = lock_names[j];
        g_locks[j].owner_tid = -1;
    }
    for (int i = 0; i < NUM_LIVE_THREADS; i++) {
        g_waiting_lock[i] = -1;
        g_abort_flag[i] = 0;
    }
    g_finished_count = 0;
}

/*
 * Ham boc (Wrapper) xin khoa Mutex co ghi nhan trang thai vao Lock Registry.
 * Tra ve 0 neu chiem khoa thanh cong, tra ve -1 neu bi Watcher yeu cau Rollback.
 */
static int tracked_mutex_lock(int tid, int lock_id) {
    pthread_mutex_lock(&g_reg_lock);
    if (pthread_mutex_trylock(&g_locks[lock_id].mutex) == 0) {
        g_locks[lock_id].owner_tid = tid;
        g_waiting_lock[tid] = -1;
        printf("[%s] Da chiem khoa %s thanh cong.\n",
               g_thread_names[tid], g_locks[lock_id].name);
        pthread_mutex_unlock(&g_reg_lock);
        return 0;
    }

    g_waiting_lock[tid] = lock_id;
    printf("[%s] Dang cho khoa %s (hien do %s nam giu)...\n",
           g_thread_names[tid],
           g_locks[lock_id].name,
           g_locks[lock_id].owner_tid >= 0 ? g_thread_names[g_locks[lock_id].owner_tid] : "None");
    pthread_mutex_unlock(&g_reg_lock);

    while (1) {
        usleep(40000); /* 40ms */
        pthread_mutex_lock(&g_reg_lock);
        if (g_abort_flag[tid]) {
            g_waiting_lock[tid] = -1;
            g_abort_flag[tid] = 0;
            pthread_mutex_unlock(&g_reg_lock);
            return -1; /* Bi chon lam Victim de Rollback giai cuu Deadlock */
        }
        if (pthread_mutex_trylock(&g_locks[lock_id].mutex) == 0) {
            g_locks[lock_id].owner_tid = tid;
            g_waiting_lock[tid] = -1;
            printf("[%s] Da chiem duoc khoa %s sau khi cho!\n",
                   g_thread_names[tid], g_locks[lock_id].name);
            pthread_mutex_unlock(&g_reg_lock);
            return 0;
        }
        pthread_mutex_unlock(&g_reg_lock);
    }
}

static void tracked_mutex_unlock(int tid, int lock_id) {
    pthread_mutex_lock(&g_reg_lock);
    if (g_locks[lock_id].owner_tid == tid) {
        g_locks[lock_id].owner_tid = -1;
        pthread_mutex_unlock(&g_locks[lock_id].mutex);
        printf("[%s] Da nha khoa %s.\n",
               g_thread_names[tid], g_locks[lock_id].name);
    }
    pthread_mutex_unlock(&g_reg_lock);
}

typedef struct {
    int tid;
    int first_lock;
    int second_lock;
} WorkerArgs;

static void *worker_routine(void *arg) {
    WorkerArgs *wa = (WorkerArgs *)arg;
    int tid = wa->tid;
    int l1  = wa->first_lock;
    int l2  = wa->second_lock;

    while (1) {
        if (tracked_mutex_lock(tid, l1) == 0) {
            /* Ngu ngan de tao dieu kien Hold-and-Wait dong thoi giua 3 luong */
            usleep(120000);

            if (tracked_mutex_lock(tid, l2) == 0) {
                /* Vung tranh chap (Critical Section) */
                printf("  ==> [%s] Dang xu ly giao dich voi ca 2 khoa (%s & %s)!\n",
                       g_thread_names[tid], g_locks[l1].name, g_locks[l2].name);
                usleep(60000);
                tracked_mutex_unlock(tid, l2);
                tracked_mutex_unlock(tid, l1);
                break;
            } else {
                /* Rollback khi duoc Watcher Daemon canh bao Deadlock */
                printf("  [Rollback] %s tam nha khoa %s va cho 150ms de pha vo chu trinh Deadlock!\n",
                       g_thread_names[tid], g_locks[l1].name);
                tracked_mutex_unlock(tid, l1);
                usleep(150000);
            }
        }
    }

    pthread_mutex_lock(&g_reg_lock);
    g_finished_count++;
    pthread_mutex_unlock(&g_reg_lock);
    return NULL;
}

static void *watcher_daemon_routine(void *arg) {
    (void)arg;
    int scan_round = 0;

    while (1) {
        usleep(160000); /* Quet dinh ky moi 160ms */
        pthread_mutex_lock(&g_reg_lock);
        if (g_finished_count >= NUM_LIVE_THREADS) {
            pthread_mutex_unlock(&g_reg_lock);
            break;
        }

        scan_round++;
        /* Dung do thi WFG truc tiep tu bang g_waiting_lock va owner_tid */
        int next_wait[NUM_LIVE_THREADS];
        for (int i = 0; i < NUM_LIVE_THREADS; i++) {
            int req_l = g_waiting_lock[i];
            if (req_l >= 0 && g_locks[req_l].owner_tid >= 0 &&
                g_locks[req_l].owner_tid != i) {
                next_wait[i] = g_locks[req_l].owner_tid;
            } else {
                next_wait[i] = -1;
            }
        }

        /* Phat hien chu trinh tren do thi cho giua cac luong */
        bool cycle_found = false;
        int cycle_start = -1;
        for (int start = 0; start < NUM_LIVE_THREADS; start++) {
            int curr = start;
            for (int step = 0; step < NUM_LIVE_THREADS && curr != -1; step++) {
                curr = next_wait[curr];
                if (curr == start) {
                    cycle_found = true;
                    cycle_start = start;
                    break;
                }
            }
            if (cycle_found) break;
        }

        if (cycle_found) {
            printf("\n**********************************************************************\n");
            printf("[WATCHER DAEMON - Quet #%d] CANH BAO: PHAT HIEN LIVE PTHREAD DEADLOCK!\n",
                   scan_round);
            printf("Chu trinh khoa cheo (Circular Wait) giua cac luong POSIX:\n  ");
            int curr = cycle_start;
            for (int step = 0; step < NUM_LIVE_THREADS; step++) {
                int l_id = g_waiting_lock[curr];
                int holder = next_wait[curr];
                printf("%s --(cho %s)--> ", g_thread_names[curr], g_locks[l_id].name);
                curr = holder;
                if (curr == cycle_start) break;
            }
            printf("%s\n", g_thread_names[cycle_start]);

            /* Chon luong co chi so cao nhat trong chu trinh lam Victim de Rollback */
            int victim_tid = NUM_LIVE_THREADS - 1;
            printf("[WATCHER DAEMON] Kich hoat Preemptive Rollback tren Victim: %s\n",
                   g_thread_names[victim_tid]);
            printf("**********************************************************************\n\n");
            g_abort_flag[victim_tid] = 1;
        }
        pthread_mutex_unlock(&g_reg_lock);
    }
    return NULL;
}

int run_live_pthread_simulation(void) {
    printf("======================================================================\n");
    printf("MO PHONG & GIAM SAT DEADLOCK THOI GIAN THUC TREN POSIX PTHREAD\n");
    printf("Kich ban: 3 luong (T0, T1, T2) chiem va cho cheo 3 Mutex (M0, M1, M2)\n");
    printf("======================================================================\n");

    init_lock_registry();

    pthread_t workers[NUM_LIVE_THREADS];
    pthread_t watcher;
    WorkerArgs args[NUM_LIVE_THREADS] = {
        {0, 0, 1}, /* T0 giu M0, xin M1 */
        {1, 1, 2}, /* T1 giu M1, xin M2 */
        {2, 2, 0}  /* T2 giu M2, xin M0 -> Tao chu trinh T0 -> T1 -> T2 -> T0 */
    };

    pthread_create(&watcher, NULL, watcher_daemon_routine, NULL);
    for (int i = 0; i < NUM_LIVE_THREADS; i++) {
        pthread_create(&workers[i], NULL, worker_routine, &args[i]);
    }

    for (int i = 0; i < NUM_LIVE_THREADS; i++) {
        pthread_join(workers[i], NULL);
    }
    pthread_join(watcher, NULL);

    printf("======================================================================\n");
    printf("=> KET QUA LIVE MONITOR: Ca 3 luong POSIX da hoan tat giao dich an toan\n");
    printf("   sau khi Watcher Daemon phat hien Deadlock va Rollback thanh cong!\n");
    printf("======================================================================\n");
    return 0;
}
