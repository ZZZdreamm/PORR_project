#include "common.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

double bubble_phase(double *a, long from, long to)
{
    double diff_norm2 = 0.0;
    for (long i = from; i < to; i += 2)
        diff_norm2 += exchange_pair(a, i);
    return diff_norm2;
}

long pair_start(long first, long n, int t, int p)
{
    long pairs = (n - first) / 2;
    return first + 2 * (pairs * t / p);
}

int cauchy_update(int calm, double diff_norm2)
{
    return sqrt(diff_norm2) <= CAUCHY_EPS ? calm + 1 : 0;
}

double *alloc_array(long n)
{
    double *a = malloc((size_t)n * sizeof(double));
    if (a == NULL) {
        fprintf(stderr, "Brak pamieci na %ld elementow\n", n);
        exit(EXIT_FAILURE);
    }
    return a;
}

/* SplitMix64; wartosci z przedzialu [-1, 1) */
void generate_data(double *a, long n, unsigned long seed)
{
    unsigned long state = seed;
    for (long i = 0; i < n; i++) {
        unsigned long z = (state += 0x9E3779B97F4A7C15UL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9UL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBUL;
        z ^= z >> 31;
        a[i] = (double)(z >> 11) * 0x1p-52 - 1.0;
    }
}

double wall_time(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

static int compare_doubles(const void *x, const void *y)
{
    double a = *(const double *)x;
    double b = *(const double *)y;
    return (a > b) - (a < b);
}

double residual_norm(const double *sorted, long n, unsigned long seed)
{
    double *reference = alloc_array(n);
    double sum = 0.0;

    generate_data(reference, n, seed);
    qsort(reference, (size_t)n, sizeof(double), compare_doubles);
    for (long i = 0; i < n; i++) {
        double d = sorted[i] - reference[i];
        sum += d * d;
    }
    free(reference);
    return sqrt(sum);
}

long parse_positive(const char *text, const char *name)
{
    char *end;
    long value = strtol(text, &end, 10);
    if (*text == '\0' || *end != '\0' || value < 1) {
        fprintf(stderr, "Niepoprawna wartosc %s: %s\n", name, text);
        exit(EXIT_FAILURE);
    }
    return value;
}

void report_result(const char *version, long n, int p, unsigned long seed,
                   long iterations, double seconds, double residual)
{
    printf("%s,%ld,%d,%lu,%ld,%.6f,%.6e\n", version, n, p, seed, iterations,
           seconds, residual);
    if (residual != 0.0) {
        fprintf(stderr, "BLAD: residuum %.6e dla %s, n=%ld, p=%d\n", residual,
                version, n, p);
        exit(EXIT_FAILURE);
    }
}
