/*
 * Wersja rownolegla: procesy wspolbiezne (fork + pamiec dzielona).
 *
 * Algorytm jest ten sam co bubble_sort_oddeven() z bubble_seq.c. Pary jednej
 * fazy sa rozlaczne; kazdy z p procesow obsluguje osobny ich fragment przez
 * bubble_phase(). Synchronizacja faz odbywa sie przez cykliczna bariere
 * zbudowana z pthread_mutex_t i pthread_cond_t z atrybutem
 * PTHREAD_PROCESS_SHARED — dziala na Linuksie i macOS.
 *
 * Uzycie: ./bubble_proc n p [seed]
 */

#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif

#include "common.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

/* Na macOS MAP_ANONYMOUS nie istnieje — uzywana jest starsza nazwa MAP_ANON */
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

#define CACHELINE 64

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
    int             waiting;
    int             total;
    int             generation;
} proc_barrier_t;

static void proc_barrier_wait(proc_barrier_t *b)
{
    pthread_mutex_lock(&b->mutex);
    int gen = b->generation;
    if (++b->waiting == b->total) {
        b->generation++;
        b->waiting = 0;
        pthread_cond_broadcast(&b->cond);
    } else {
        while (gen == b->generation)
            pthread_cond_wait(&b->cond, &b->mutex);
    }
    pthread_mutex_unlock(&b->mutex);
}

/* Naglowek pamieci dzielonej - bariera i zmienne sterujace */
typedef struct {
    proc_barrier_t barrier;
    long           phases;
    int            calm;
} ctrl_t;

/*
 * Slot na norme czesciowa procesu t wypadowany do linii cache,
 * zeby zapisy do norm[t] i norm[t+1] trafialy w rozne linie cache
 * i nie powodowaly false sharing
 */
typedef struct {
    double val;
    char   pad[CACHELINE - sizeof(double)];
} norm_slot_t;

static size_t round_up(size_t n, size_t align)
{
    return (n + align - 1) / align * align;
}

/*
 * Petla sortowania dla procesu t = 0, ..., p-1
 * Schemat dwoch barier na faze jest identyczny jak w bubble_omp.c
 */
static void worker(ctrl_t *ctrl, norm_slot_t *norms, double *a, long n,
                   int t, int p)
{
    while (ctrl->calm < CAUCHY_CALM_PHASES) {
        long first = ctrl->phases % 2;
        long from  = pair_start(first, n, t, p);
        long to    = pair_start(first, n, t + 1, p);

        norms[t].val = bubble_phase(a, from, to);

        /* Bariera 1 - wszystkie procesy skonczyly faze, normy czesciowe gotowe */
        proc_barrier_wait(&ctrl->barrier);

        if (t == 0) {
            double total = 0.0;
            for (int i = 0; i < p; i++)
                total += norms[i].val;
            ctrl->phases++;
            ctrl->calm = cauchy_update(ctrl->calm, total);
        }

        /* Bariera 2 - proces t=0 zasumnowal normy i zaktualizowal phases/calm */
        proc_barrier_wait(&ctrl->barrier);
    }
}

static void barrier_init(proc_barrier_t *b, int n)
{
    pthread_mutexattr_t mattr;
    pthread_mutexattr_init(&mattr);
    pthread_mutexattr_setpshared(&mattr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&b->mutex, &mattr);
    pthread_mutexattr_destroy(&mattr);

    pthread_condattr_t cattr;
    pthread_condattr_init(&cattr);
    pthread_condattr_setpshared(&cattr, PTHREAD_PROCESS_SHARED);
    pthread_cond_init(&b->cond, &cattr);
    pthread_condattr_destroy(&cattr);

    b->waiting    = 0;
    b->total      = n;
    b->generation = 0;
}

static void barrier_destroy(proc_barrier_t *b)
{
    pthread_cond_destroy(&b->cond);
    pthread_mutex_destroy(&b->mutex);
}

int main(int argc, char **argv)
{
    long n, phases;
    int p;
    unsigned long seed = DEFAULT_SEED;
    double start, seconds;

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Uzycie: %s n p [seed]\n", argv[0]);
        return EXIT_FAILURE;
    }
    n = parse_positive(argv[1], "n");
    p = (int)parse_positive(argv[2], "p");
    if (argc == 4)
        seed = (unsigned long)parse_positive(argv[3], "seed");

    /* ctrl jest wypadowany do granicy linii cache, zeby normy[0] nie dzielily linii z ctrl */
    size_t ctrl_sz  = round_up(sizeof(ctrl_t), CACHELINE);
    size_t norms_sz = (size_t)p * sizeof(norm_slot_t);
    size_t arr_sz   = (size_t)n * sizeof(double);
    size_t total    = ctrl_sz + norms_sz + arr_sz;

    char *mem = mmap(NULL, total, PROT_READ | PROT_WRITE,
                     MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) {
        perror("mmap");
        return EXIT_FAILURE;
    }

    ctrl_t      *ctrl  = (ctrl_t *)mem;
    norm_slot_t *norms = (norm_slot_t *)(mem + ctrl_sz);
    double      *a     = (double *)(mem + ctrl_sz + norms_sz);

    barrier_init(&ctrl->barrier, p);
    ctrl->phases = 0;
    ctrl->calm   = 0;

    generate_data(a, n, seed);

    start = wall_time();

    pid_t *pids = malloc((size_t)(p - 1) * sizeof(pid_t));
    if (pids == NULL) {
        fprintf(stderr, "Brak pamieci na tablice PID\n");
        return EXIT_FAILURE;
    }

    for (int t = 1; t < p; t++) {
        pids[t - 1] = fork();
        if (pids[t - 1] < 0) {
            perror("fork");
            return EXIT_FAILURE;
        }
        if (pids[t - 1] == 0) {
            worker(ctrl, norms, a, n, t, p);
            exit(0);
        }
    }

    worker(ctrl, norms, a, n, 0, p);

    for (int t = 0; t < p - 1; t++)
        waitpid(pids[t], NULL, 0);

    seconds = wall_time() - start;
    phases  = ctrl->phases;

    free(pids);
    report_result("proc", n, p, seed, phases, seconds, residual_norm(a, n, seed));

    barrier_destroy(&ctrl->barrier);
    munmap(mem, total);
    return EXIT_SUCCESS;
}
