/*
 * Wersja rownolegla: przesylanie komunikatow (MPI).
 *
 * Algorytm jest ten sam co bubble_sort_oddeven() z bubble_seq.c. Proces 0
 * generuje dane i rozsyla bloki przez MPI_Scatterv. Granice blokow wyznacza
 * pair_start() dla fazy parzystej, czyli tak samo jak podzial par w OpenMP,
 * wiec kazdy blok zaczyna sie od parzystego indeksu globalnego. W fazie
 * parzystej wszystkie pary leza wewnatrz blokow. W nieparzystej para na styku
 * dwoch blokow jest rozdzielona: sasiedzi wymieniaja sie jej elementami przez
 * MPI_Sendrecv i kazdy zostawia u siebie wlasciwy.
 *
 * Uzycie: mpirun -np p ./bubble_mpi n [seed]
 */
#include "common.h"

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/* Blok procesu r obejmuje indeksy globalne od block_start(n, r, p)
 * do block_start(n, r + 1, p). Gdy n < 2p, czesc blokow jest pusta. */
static long block_start(long n, int r, int p)
{
    return r == p ? n : pair_start(0, n, r, p);
}

/* Najblizszy proces z niepustym blokiem w kierunku step (-1 albo +1). */
static int neighbor(long n, int rank, int p, int step)
{
    for (int r = rank + step; r >= 0 && r < p; r += step)
        if (block_start(n, r, p) < block_start(n, r + 1, p))
            return r;
    return MPI_PROC_NULL;
}

/*
 * Obsluguje pary na granicach niepustego bloku a[0..len). left i right to
 * sasiedzi, z ktorymi para na granicy nalezy do biezacej fazy, albo
 * MPI_PROC_NULL. Dwa przesuniecia (w prawo i w lewo) przebiegaja rownoczesnie
 * na wszystkich granicach. Obaj sasiedzi porownuja te sama pare przez
 * exchange_pair(), wiec podejmuja te sama decyzje: lewy zostawia mniejszy
 * element, prawy wiekszy. Wklad 2d^2 do normy dolicza tylko lewy, zeby kazda
 * zamiana byla policzona dokladnie raz.
 */
static double exchange_boundaries(double *a, long len, int left, int right)
{
    double pair[2], from_left = 0.0, from_right = 0.0, diff_norm2 = 0.0;

    MPI_Sendrecv(&a[len - 1], 1, MPI_DOUBLE, right, 0, &from_left, 1,
                 MPI_DOUBLE, left, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    MPI_Sendrecv(&a[0], 1, MPI_DOUBLE, left, 1, &from_right, 1, MPI_DOUBLE,
                 right, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (right != MPI_PROC_NULL) {
        pair[0] = a[len - 1];
        pair[1] = from_right;
        diff_norm2 += exchange_pair(pair, 0);
        a[len - 1] = pair[0];
    }
    if (left != MPI_PROC_NULL) {
        pair[0] = from_left;
        pair[1] = a[0];
        exchange_pair(pair, 0);
        a[0] = pair[1];
    }
    return diff_norm2;
}

/*
 * Sortuje blok a[0..len) zaczynajacy sie od indeksu globalnego lo. Kazdy
 * proces dostaje z MPI_Allreduce te sama norme, wiec wszystkie koncza po tej
 * samej liczbie faz. Zwraca liczbe faz.
 */
static long bubble_sort_mpi(double *a, long lo, long len, int left, int right)
{
    long phases = 0;
    int calm = 0;

    while (calm < CAUCHY_CALM_PHASES) {
        long first = phases % 2;
        double local = 0.0, diff_norm2;
        /* Parzystosc fazy dotyczy indeksow globalnych: para (i, i+1) nalezy
         * do fazy, gdy i % 2 == first. Na granicy lewej i = lo - 1, na prawej
         * i = lo + len - 1. Obaj sasiedzi licza to z tego samego i, wiec
         * kazde MPI_Sendrecv ma odpowiednik po drugiej stronie. */
        int to_left = left != MPI_PROC_NULL && (lo - 1) % 2 == first
                          ? left : MPI_PROC_NULL;
        int to_right = right != MPI_PROC_NULL && (lo + len - 1) % 2 == first
                           ? right : MPI_PROC_NULL;

        if (to_left != MPI_PROC_NULL || to_right != MPI_PROC_NULL)
            local += exchange_boundaries(a, len, to_left, to_right);
        if (len > 1)
            local += bubble_phase(a, (lo + first) % 2, len - 1);

        MPI_Allreduce(&local, &diff_norm2, 1, MPI_DOUBLE, MPI_SUM,
                      MPI_COMM_WORLD);
        phases++;
        calm = cauchy_update(calm, diff_norm2);
    }
    return phases;
}

int main(int argc, char **argv)
{
    int rank, p, left, right;
    int *counts = NULL, *displs = NULL;
    long n, lo, len, phases;
    unsigned long seed = DEFAULT_SEED;
    double *data = NULL, *block, start = 0.0, seconds = 0.0;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (argc < 2 || argc > 3) {
        if (rank == 0)
            fprintf(stderr, "Uzycie: mpirun -np p %s n [seed]\n", argv[0]);
        MPI_Finalize();
        return EXIT_FAILURE;
    }
    n = parse_positive(argv[1], "n");
    if (argc == 3)
        seed = (unsigned long)parse_positive(argv[2], "seed");

    lo = block_start(n, rank, p);
    len = block_start(n, rank + 1, p) - lo;
    block = alloc_array(len > 0 ? len : 1); /* malloc(0) moze dac NULL */
    left = len > 0 ? neighbor(n, rank, p, -1) : MPI_PROC_NULL;
    right = len > 0 ? neighbor(n, rank, p, +1) : MPI_PROC_NULL;

    if (rank == 0) {
        data = alloc_array(n);
        generate_data(data, n, seed);
        counts = malloc(2 * (size_t)p * sizeof(int));
        if (counts == NULL) {
            fprintf(stderr, "Brak pamieci na tablice blokow\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
        displs = counts + p;
        for (int r = 0; r < p; r++) {
            displs[r] = (int)block_start(n, r, p);
            counts[r] = (int)(block_start(n, r + 1, p) - displs[r]);
        }
    }

    /* Czas obejmuje rozeslanie i zebranie danych: to koszt tej wersji. */
    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0)
        start = wall_time();
    MPI_Scatterv(data, counts, displs, MPI_DOUBLE, block, (int)len,
                 MPI_DOUBLE, 0, MPI_COMM_WORLD);
    phases = bubble_sort_mpi(block, lo, len, left, right);
    MPI_Gatherv(block, (int)len, MPI_DOUBLE, data, counts, displs, MPI_DOUBLE,
                0, MPI_COMM_WORLD);
    if (rank == 0)
        seconds = wall_time() - start;

    free(block);
    MPI_Finalize();

    /* report_result() konczy program bledem, gdy residuum nie jest zerowe;
     * po MPI_Finalize() mpirun zglosi wtedy po prostu niezerowy kod wyjscia. */
    if (rank == 0) {
        report_result("mpi", n, p, seed, phases, seconds,
                      residual_norm(data, n, seed));
        free(counts);
        free(data);
    }
    return EXIT_SUCCESS;
}
