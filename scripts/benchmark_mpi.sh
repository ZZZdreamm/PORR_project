#!/usr/bin/env bash
# Pomiary wersji MPI do sprawozdania: wyniki trafiaja do results/mpi.csv.
# Plik zawiera tez wiersze seq i classic z tej samej maszyny, bo
# scripts/analyze.py liczy przyspieszenie wzgledem bubble_seq.
#
# Uzycie: make bubble_seq bubble_mpi && ./scripts/benchmark_mpi.sh
#         ./scripts/analyze.py results/mpi.csv mpi
#
# Ustawienia mozna zmienic zmiennymi srodowiska, np. na laptopie z 6 rdzeniami:
#   PROCS="1 2 3 4 6" ./scripts/benchmark_mpi.sh
# Liczba procesow nie powinna przekraczac liczby rdzeni: mpirun odmowi
# uruchomienia, a wymuszone --oversubscribe dalby czasy bez wartosci.
set -euo pipefail
cd "$(dirname "$0")/.."

SIZES=${SIZES:-"100000 200000 380000"}
CLASSIC_SIZES=${CLASSIC_SIZES:-"100000 200000"}  # 380000 to ponad 2 minuty
PROCS=${PROCS:-"1 2 3 4 6 8"}
REPEATS=${REPEATS:-5}
MPIRUN=${MPIRUN:-mpirun}
OUT=results/mpi.csv

mkdir -p results
echo "version,n,p,seed,iterations,seconds,residual" > "$OUT"

for n in $CLASSIC_SIZES; do
    ./bubble_seq "$n" 2026 classic >> "$OUT"
done
for rep in $(seq "$REPEATS"); do
    for n in $SIZES; do
        ./bubble_seq "$n" >> "$OUT"
        for p in $PROCS; do
            $MPIRUN -np "$p" ./bubble_mpi "$n" >> "$OUT"
        done
    done
done
