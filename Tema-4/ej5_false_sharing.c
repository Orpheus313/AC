// Ejercicio 5f: coste de la comparticion falsa (false sharing).
// Compilar:  gcc -O2 -pthread ej5_false_sharing.c -o ej5
// Ejecutar:  ./ej5 [cpu_hilo0 cpu_hilo1]     (por defecto 0 y 2)
// Variante:  anade -DATOMICO para usar una suma atomica (lock add en x86), que
//            impide que el store buffer agrupe incrementos y muestra el efecto entero.
// Elige dos CPU logicas de cores fisicos DISTINTOS (mira `lscpu -e`).
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_THREADS 2
#define LINEA 64
#define N 100000000LL          // iteraciones por hilo
#define REPS 22

#ifdef ATOMICO
#define SUMA(p, i) __atomic_fetch_add((p), (i), __ATOMIC_RELAXED)
#else
#define SUMA(p, i) (*(p) += (i))
#endif

// Version 1: los dos contadores caen en la misma linea.
alignas(LINEA) volatile uint64_t totales[NUM_THREADS];

// Version 2: cada contador ocupa su propia linea.
struct contador { alignas(LINEA) volatile uint64_t v; };
struct contador separados[NUM_THREADS];

static int cpu[NUM_THREADS] = {0, 2};
static pthread_barrier_t salida;

typedef struct { int id; volatile uint64_t *p; } arg_t;

// volatile obliga a un load y un store por iteracion; sin el, el compilador
// acumularia en un registro y la comparticion falsa desapareceria.
static void *trabajo(void *x) {
    arg_t *a = x;
    cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu[a->id], &s);
    if (pthread_setaffinity_np(pthread_self(), sizeof s, &s)) perror("afinidad");
    long long inicio = a->id * N + 1, fin = (a->id + 1) * N;
    volatile uint64_t *p = a->p;
    pthread_barrier_wait(&salida);
    for (long long i = inicio; i <= fin; i++)
        SUMA(p, i);
    return NULL;
}

static double medir(volatile uint64_t *p0, volatile uint64_t *p1) {
    pthread_t h[NUM_THREADS];
    arg_t a[NUM_THREADS] = {{0, p0}, {1, p1}};
    struct timespec t0, t1;
    *p0 = *p1 = 0;
    pthread_barrier_init(&salida, NULL, NUM_THREADS + 1);
    for (int i = 0; i < NUM_THREADS; i++) pthread_create(&h[i], NULL, trabajo, &a[i]);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    pthread_barrier_wait(&salida);
    for (int i = 0; i < NUM_THREADS; i++) pthread_join(h[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    pthread_barrier_destroy(&salida);
    uint64_t n = 2ULL * N;
    if (*p0 + *p1 != n * (n + 1) / 2) { puts("RESULTADO INCORRECTO"); exit(1); }
    return (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
}

static int cmp(const void *a, const void *b) {
    double x = *(double *)a, y = *(double *)b; return (x > y) - (x < y);
}

int main(int argc, char **argv) {
    if (argc == 3) { cpu[0] = atoi(argv[1]); cpu[1] = atoi(argv[2]); }
    double m[REPS], s[REPS];
    for (int r = 0; r < REPS; r++) {
        m[r] = medir(&totales[0], &totales[1]);
        s[r] = medir(&separados[0].v, &separados[1].v);
    }
    qsort(m, REPS, sizeof *m, cmp); qsort(s, REPS, sizeof *s, cmp);
    printf("CPU %d y %d, %lld iteraciones por hilo, %d repeticiones\n", cpu[0], cpu[1], N, REPS);
    printf("misma linea     mediana %.3f s  (min %.3f, max %.3f)  %.2f ns/iter\n", m[REPS/2], m[0], m[REPS-1], m[REPS/2] / N * 1e9);
    printf("lineas distintas mediana %.3f s  (min %.3f, max %.3f)  %.2f ns/iter\n", s[REPS/2], s[0], s[REPS-1], s[REPS/2] / N * 1e9);
    printf("cociente de medianas: %.2f\n", m[REPS/2] / s[REPS/2]);
}
