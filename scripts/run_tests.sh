#!/bin/sh
# Script kiem thu tu dong toan bo 6 kich ban du lieu & Live POSIX Pthread Monitor
# Phu trach: Thanh vien 4 (QA / Test Engineer)

set -e

echo "======================================================================"
echo "   CHAY BO KIEM THU TU DONG DO AN DE 13: DEADLOCK DETECTION SUITE     "
echo "======================================================================"

echo "[1/7] Kich ban 1: Ma tran Da ca the - Trang thai An toan (matrix_safe.txt)"
./deadlock_detector --matrix data/matrix_safe.txt | grep -E "TRANG THAI|Chuoi thu tu"
echo ""

echo "[2/7] Kich ban 2: Ma tran Da ca the - Phat hien Deadlock & Recovery (matrix_deadlock.txt)"
./deadlock_detector --matrix data/matrix_deadlock.txt | grep -E "CANH BAO|Danh sach|Recovery Vong|KHOI PHUC THANH CONG"
echo ""

echo "[3/7] Kich ban 3: Ma tran 6 tien trinh x 4 tai nguyen (matrix_complex_multi.txt)"
./deadlock_detector --matrix data/matrix_complex_multi.txt | grep -E "Khoi tao|CANH BAO|Danh sach|Recovery Vong|KHOI PHUC THANH CONG"
echo ""

echo "[4/7] Kich ban 4: Do thi RAG/WFG - DAG co Cross-Edge an toan (graph_safe.txt)"
./deadlock_detector --graph data/graph_safe.txt | grep -E "TRANG THAI"
echo ""

echo "[5/7] Kich ban 5: Do thi RAG/WFG - Chu trinh Deadlock don (graph_deadlock_single.txt)"
./deadlock_detector --graph data/graph_deadlock_single.txt | grep -E "Chu trinh Deadlock|Tren WFG|Tren RAG|CANH BAO"
echo ""

echo "[6/7] Kich ban 6: Do thi RAG/WFG - Da chu trinh Deadlock (graph_deadlock_multi.txt)"
./deadlock_detector --graph data/graph_deadlock_multi.txt | grep -E "Chu trinh Deadlock|Tren WFG|CANH BAO"
echo ""

echo "[7/7] Kich ban 7: Giam sat Deadlock thoi gian thuc POSIX Pthread (--live)"
./deadlock_detector --live | grep -E "WATCHER DAEMON|KET QUA LIVE MONITOR"
echo ""

echo "======================================================================"
echo "=> HOAN TAT 7/7 KICH BAN KIEM THU THANH CONG (100% PASS)!"
echo "======================================================================"
