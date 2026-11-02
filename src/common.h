/*
 * Wspolna czesc wszystkich wersji (sekwencyjnej i rownoleglych).
 * Kazda wersja musi uzywac exchange_pair() oraz funkcji z common.c, zeby
 * wszystkie sortowaly te same dane i tak samo sprawdzaly wyniki.
 */
#ifndef COMMON_H
#define COMMON_H

/*
 * Prog kryterium Cauchy'ego. Wartosc 0 oznacza pelne posortowanie: kazdy
 * dodatni prog moglby zostawic w tablicy pary w zlej kolejnosci.
 */
#define CAUCHY_EPS 0.0

/* Faza parzysta i nieparzysta obejmuja rozne pary, wiec dopiero dwie
 * kolejne fazy bez zmian oznaczaja, ze ciag sie ustabilizowal. */
#define CAUCHY_CALM_PHASES 2

#define DEFAULT_SEED 2026UL

/*
 * Porownuje pare (i, i+1) i w razie potrzeby ja zamienia. Zwraca wklad tej
 * pary do ||x^(k) - x^(k-1)||^2: zamiana zmienia dwa elementy o d, wiec
 * wklad wynosi 2d^2. Dane z generate_data() roznia sie co najmniej o 2^-52,
 * wiec d^2 nie ulega niedomiarowi do zera.
 */
static inline double exchange_pair(double *a, long i)
{
    double d = a[i] - a[i + 1];
    if (d > 0.0) {
        double tmp = a[i];
        a[i] = a[i + 1];
        a[i + 1] = tmp;
        return 2.0 * d * d;
    }
    return 0.0;
}

/*
 * Wykonuje fragment fazy: pary from, from+2, ... mniejsze od to. Zwraca wklad
 * do ||x^(k) - x^(k-1)||^2. Funkcja lezy w common.c, zeby wszystkie wersje CPU
 * wykonywaly ten sam kod maszynowy: po wstawieniu petli do kazdego programu
 * z osobna czasy roznily sie o ok. 20%, co falszowalo przyspieszenia. Z tego
 * samego powodu Makefile wymusza wyrownanie petli.
 */
double bubble_phase(double *a, long from, long to);

/*
 * Pierwsza para czesci t z p w fazie zaczynajacej sie od pary first. Czesc t
 * obejmuje pary od pair_start(first, n, t, p) do pair_start(first, n, t+1, p).
 */
long pair_start(long first, long n, int t, int p);

/* Aktualizuje licznik faz spelniajacych kryterium Cauchy'ego. */
int cauchy_update(int calm, double diff_norm2);

double *alloc_array(long n);

/* Generator deterministyczny: ten sam (n, seed) daje ten sam ciag wszedzie. */
void generate_data(double *a, long n, unsigned long seed);

double wall_time(void);

/*
 * Norma residuum ||y - y_ref||_2, gdzie y_ref to dane wejsciowe posortowane
 * przez qsort. Wynosi 0 tylko wtedy, gdy y jest posortowana permutacja danych.
 */
double residual_norm(const double *sorted, long n, unsigned long seed);

long parse_positive(const char *text, const char *name);

/* Wypisuje wiersz CSV i konczy program bledem, jesli residuum nie jest zerowe. */
void report_result(const char *version, long n, int p, unsigned long seed,
                   long iterations, double seconds, double residual);

#endif
