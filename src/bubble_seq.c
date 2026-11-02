/*
 * Wersja sekwencyjna.
 *
 * bubble_sort_oddeven() to wersja bazowa, z ktorej pochodza wszystkie wersje
 * rownolegle, i to jej czas jest T(n, 1) we wzorze na przyspieszenie.
 * bubble_sort_classic() to podrecznikowy wariant: sluzy tylko do porownania.
 *
 * Uzycie: ./bubble_seq n [seed] [classic]
 */
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Sortowanie babelkowe odd-even (brick sort). Iteracja k to jedna faza:
 * porownanie par (0,1), (2,3), ... albo (1,2), (3,4), ... naprzemiennie.
 * Pary w jednej fazie sa rozlaczne, wiec mozna je przetwarzac niezaleznie.
 * Zwraca liczbe wykonanych faz.
 */
static long bubble_sort_oddeven(double *a, long n)
{
    long phases = 0;
    int calm = 0;

    while (calm < CAUCHY_CALM_PHASES) {
        double diff_norm2 = bubble_phase(a, phases % 2, n - 1);
        phases++;
        calm = cauchy_update(calm, diff_norm2);
    }
    return phases;
}

/*
 * Klasyczne sortowanie babelkowe. Iteracja k to jedno przejscie; before
 * przechowuje poprzednia wartosc a[i], bo przenoszony element nadpisuje ja
 * jeszcze przed policzeniem roznicy. Zwraca liczbe przejsc.
 */
static long bubble_sort_classic(double *a, long n)
{
    long passes = 0;
    long last = n - 1;
    int calm = 0;

    while (calm < 1 && last >= 0) {
        double diff_norm2 = 0.0;
        double before = a[0];
        for (long i = 0; i < last; i++) {
            double next_before = a[i + 1];
            double d;
            exchange_pair(a, i);
            d = a[i] - before;
            diff_norm2 += d * d;
            before = next_before;
        }
        diff_norm2 += (a[last] - before) * (a[last] - before);
        last--;
        passes++;
        calm = cauchy_update(calm, diff_norm2);
    }
    return passes;
}

int main(int argc, char **argv)
{
    long n, iterations;
    unsigned long seed = DEFAULT_SEED;
    int classic;
    double *a, start, seconds;

    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Uzycie: %s n [seed] [classic]\n", argv[0]);
        return EXIT_FAILURE;
    }
    n = parse_positive(argv[1], "n");
    if (argc >= 3)
        seed = (unsigned long)parse_positive(argv[2], "seed");
    classic = argc == 4 && strcmp(argv[3], "classic") == 0;

    a = alloc_array(n);
    generate_data(a, n, seed);

    start = wall_time();
    iterations = classic ? bubble_sort_classic(a, n) : bubble_sort_oddeven(a, n);
    seconds = wall_time() - start;

    report_result(classic ? "classic" : "seq", n, 1, seed, iterations, seconds,
                  residual_norm(a, n, seed));
    free(a);
    return EXIT_SUCCESS;
}
