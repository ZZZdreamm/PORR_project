CC ?= gcc
# Wyrownanie jest potrzebne do porownywania czasow: ta sama petla pod innym
# adresem potrafi dzialac o ok. 15% szybciej lub wolniej.
CFLAGS ?= -O2 -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra \
          -falign-functions=64 -falign-loops=64
LDLIBS = -lm

COMMON = src/common.c src/common.h

all: bubble_seq bubble_omp bubble_proc

bubble_seq: src/bubble_seq.c $(COMMON)
	$(CC) $(CFLAGS) src/bubble_seq.c src/common.c -o $@ $(LDLIBS)

bubble_omp: src/bubble_omp.c $(COMMON)
	$(CC) $(CFLAGS) -fopenmp src/bubble_omp.c src/common.c -o $@ $(LDLIBS)

bubble_proc: src/bubble_proc.c $(COMMON)
	$(CC) $(CFLAGS) src/bubble_proc.c src/common.c -o $@ $(LDLIBS) -lpthread

check: all
	./scripts/check.sh

clean:
	rm -f bubble_seq bubble_omp bubble_proc

.PHONY: all check clean
