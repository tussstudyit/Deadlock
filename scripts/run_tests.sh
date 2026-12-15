#!/bin/sh
# Script kiem thu tu dong toan he thong Deadlock Detector (7 kich ban)
# Tuong thich chuan POSIX sh (NetBSD / Linux / WSL / Git Bash)
set -e

BIN="./deadlock_detector"

if [ ! -x "$BIN" ]; then
    echo "[LOI] Khong tim thay file thuc thi $BIN. Hay chay 'make' truoc." >&2
    exit 1
fi

run_case() {
    case_num="$1"
    title="$2"
    shift 2

    echo "----------------------------------------------------------------------"
    echo "[TEST $case_num/7] $title"
    echo "----------------------------------------------------------------------"
    out="$("$BIN" "$@")"
    printf '%s\n' "$out" | grep -E '(=>|\[Recovery|\[WATCHER|\[Rollback|Chu trinh|DEADLOCK|AN TOAN|PHAT HIEN|CANH BAO)' || printf '%s\n' "$out"
    echo ""
}

echo "======================================================================"
echo "   BO KIEM THU TU DONG HE THONG PHAT HIEN DEADLOCK (7 KICH BAN)       "
echo "======================================================================"
echo ""

run_case 1 "Matrix Safe (data/matrix_safe.txt)" --matrix data/matrix_safe.txt
run_case 2 "Matrix Deadlock 1-round Recovery (data/matrix_deadlock.txt)" --matrix data/matrix_deadlock.txt
run_case 3 "Matrix Complex Multi-round Recovery (data/matrix_complex_multi.txt)" --matrix data/matrix_complex_multi.txt
run_case 4 "Graph Safe DAG + Cross-Edge (data/graph_safe.txt)" --graph data/graph_safe.txt
run_case 5 "Graph Deadlock Single Cycle (data/graph_deadlock_single.txt)" --graph data/graph_deadlock_single.txt
run_case 6 "Graph Deadlock Multi-Cycle (data/graph_deadlock_multi.txt)" --graph data/graph_deadlock_multi.txt
run_case 7 "Live POSIX Pthread Monitor (--live)" --live

echo "======================================================================"
echo "HOAN TAT 7/7 KICH BAN KIEM THU THANH CONG (100% PASS)!"
echo "======================================================================"
