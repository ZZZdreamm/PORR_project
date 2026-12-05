#!/usr/bin/env bash
# Testy poprawnosci. Programy same koncza sie bledem przy niezerowym residuum,
# a tutaj dodatkowo sprawdzamy, ze wersja rownolegla wykonuje dokladnie tyle
# faz co sekwencyjna, bo to ten sam algorytm na tych samych danych.
set -euo pipefail
cd "$(dirname "$0")/.."

export OMP_WAIT_POLICY=active

phases() { cut -d, -f5; }

for n in 1 2 3 4 5 16 1000 1001 20000; do
    for seed in 1 7 2026; do
        ./bubble_seq "$n" "$seed" classic > /dev/null
        expected=$(./bubble_seq "$n" "$seed" | phases)
        for p in 1 2 3 4 8; do
            got=$(./bubble_omp "$n" "$p" "$seed" | phases)
            if [ "$got" != "$expected" ]; then
                echo "BLAD omp: n=$n seed=$seed p=$p: faz $got zamiast $expected" >&2
                exit 1
            fi
            got=$(./bubble_proc "$n" "$p" "$seed" | phases)
            if [ "$got" != "$expected" ]; then
                echo "BLAD proc: n=$n seed=$seed p=$p: faz $got zamiast $expected" >&2
                exit 1
            fi
        done
    done
done
echo "OK: wszystkie wyniki poprawne, liczby faz zgodne"
