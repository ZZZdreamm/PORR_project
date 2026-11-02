/*
 * Wersja rownolegla: watki OpenMP.
 *
 * Algorytm jest ten sam co bubble_sort_oddeven() z bubble_seq.c. Pary jednej
 * fazy sa rozlaczne, wiec "omp for" daje kazdemu watkowi osobny ich fragment;
 * jego niejawna bariera gwarantuje, ze kolejna faza widzi komplet zmian
 * z poprzedniej.
 *
 * Uzycie: ./bubble_omp n p [seed]
 */
#include "common.h"

#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

static long bubble_sort_omp(double *a, long n, int p)
{
    long phases = 0;
    int calm = 0;
    double diff_norm2 = 0.0;

    /* Odczyt phases i calm jest bezpieczny: zapisuje je tylko "omp single",
     * a jego niejawna bariera zatrzymuje pozostale watki do konca zapisu. */
#pragma omp parallel default(none) shared(a, n, p, phases, calm, diff_norm2)
    while (calm < CAUCHY_CALM_PHASES) {
        long first = phases % 2;

#pragma omp for schedule(static) reduction(+ : diff_norm2)
        for (int t = 0; t < p; t++)
            diff_norm2 += bubble_phase(a, pair_start(first, n, t, p),
                                       pair_start(first, n, t + 1, p));

#pragma omp single
        {
            phases++;
            calm = cauchy_update(calm, diff_norm2);
            diff_norm2 = 0.0;
        }
    }
    return phases;
}

int main(int argc, char **argv)
{
    long n, phases;
    int p;
    unsigned long seed = DEFAULT_SEED;
    double *a, start, seconds;

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Uzycie: %s n p [seed]\n", argv[0]);
        return EXIT_FAILURE;
    }
    n = parse_positive(argv[1], "n");
    p = (int)parse_positive(argv[2], "p");
    if (argc == 4)
        seed = (unsigned long)parse_positive(argv[3], "seed");
    omp_set_num_threads(p);

    a = alloc_array(n);
    generate_data(a, n, seed);

    start = wall_time();
    phases = bubble_sort_omp(a, n, p);
    seconds = wall_time() - start;

    report_result("omp", n, p, seed, phases, seconds, residual_norm(a, n, seed));
    free(a);
    return EXIT_SUCCESS;
}
