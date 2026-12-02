/* cic.c — ДЗ2: перенос заряда частиц на сетку (Cloud-in-Cell), 1D и 2D.
 * СТАРТОВЫЙ КОД: реализуйте стратегии, помеченные TODO.
 *
 *   ./cic V method [N] [sigma]
 *     V      — номер варианта 1..17 (задаёт размерность, сетку, распределение)
 *     method — seq | critical | atomic | private | reduction | custom | all | test
 *     N      — число частиц (0 или нет аргумента: 2e7 в 1D, 1e7 в 2D)
 *     sigma  — переопределить распределение: 0 = равномерное,
 *              >0 = гауссов сгусток ширины sigma*L в центре
 *
 * Вывод: RESULT <контрольная сумма>, TIME <с> — время только переноса заряда.
 * Режим test: все методы сравниваются с seq, код возврата 1 при ошибке.
 * Функции-стратегии возвращают 0 (успех), 1 (ошибка), NOT_IMPL (не реализовано).
 */
#include <math.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------- варианты ---------- */
typedef struct { int dim; int m; char dist; } variant_t;
static const variant_t VARIANTS[18] = {
    {0, 0, 0},
    {1, 1024, 'U'}, {1, 1024, 'G'}, {1, 65536, 'U'}, {1, 65536, 'G'}, {1, 65536, 'C'},
    {1, 1048576, 'U'}, {1, 1048576, 'G'}, {1, 1048576, 'C'},
    {2, 64, 'U'}, {2, 64, 'G'}, {2, 512, 'U'}, {2, 512, 'G'}, {2, 512, 'C'},
    {2, 2048, 'U'}, {2, 2048, 'G'}, {2, 2048, 'C'}, {2, 128, 'C'}};

/* ---------- детерминированный ГСЧ по индексу ---------- */
static inline uint64_t mix(uint64_t x)
{
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

static inline double u01(uint64_t k) { return (mix(k) >> 11) * 0x1.0p-53; }
static inline double gauss(uint64_t k)
{
    double r = sqrt(-2.0 * log(1.0 - u01(2 * k)));
    return r * cos(2.0 * M_PI * u01(2 * k + 1));
}
static inline double wrap(double s, int m)
{
    s = fmod(s, (double)m);
    if (s < 0) s += m;
    if (s >= m) s = 0.0;
    return s;
}

/* координата частицы p по оси axis в единицах шага сетки, [0, m) */
static double coord(long p, int axis, int m, char dist, double sigma)
{
    uint64_t k = (uint64_t)p * 4 + axis * 2 + 0x1234567ULL;
    switch (dist) {
    case 'U': return wrap(u01(k) * m, m);
    case 'G': return wrap(0.5 * m + sigma * m * gauss(k), m);
    default: {                                       /* 'C': 8 кластеров */
        int c = (int)(mix((uint64_t)p ^ 0xC1u) % 8);
        double center = u01(1000 + 2 * c + axis) * m;
        return wrap(center + 0.005 * m * gauss(k), m);
    }
    }
}

/* ---------- данные задачи ---------- */
typedef struct {
    int dim, m;
    long np;
    double *x, *y;          /* y == NULL в 1D */
    size_t ng;              /* число узлов сетки: m или m*m */
} problem_t;

/* Вклад одной частицы: 2 узла в 1D, 4 узла в 2D (периодическая сетка).
   Эту функцию НЕЛЬЗЯ вызывать параллельно для одной сетки без защиты. */
static inline void deposit_one(const problem_t *P, long p, double *rho)
{
    int m = P->m;
    double sx = P->x[p];
    int i = (int)sx;
    double wx = sx - i;
    int i1 = (i + 1 == m) ? 0 : i + 1;
    if (P->dim == 1) {
        rho[i] += 1.0 - wx;
        rho[i1] += wx;
    } else {
        double sy = P->y[p];
        int j = (int)sy;
        double wy = sy - j;
        int j1 = (j + 1 == m) ? 0 : j + 1;
        rho[(size_t)i * m + j] += (1.0 - wx) * (1.0 - wy);
        rho[(size_t)i * m + j1] += (1.0 - wx) * wy;
        rho[(size_t)i1 * m + j] += wx * (1.0 - wy);
        rho[(size_t)i1 * m + j1] += wx * wy;
    }
}

/* ---------- стратегии ---------- */
#define NOT_IMPL 2
static int dep_seq(const problem_t *P, double *rho)
{
    for (long p = 0; p < P->np; p++) 
        deposit_one(P, p, rho);
    return 0;
}

/* 1. critical. TODO: parallel for по частицам; вклад частицы (deposit_one)
   защитить критической секцией. Ожидайте, что это будет медленно. */


static int dep_critical(const problem_t *P, double *rho)
{
    #pragma omp parallel for
    for (long p = 0; p < P->np;p++) {
        #pragma omp critical
        {
            deposit_one(P, p, rho);
        }
    }
    return 0;
}

/* 2. atomic. TODO: parallel for по частицам; каждое из 2 (1D) или 4 (2D)
   обновлений rho — отдельный #pragma omp atomic. Нельзя просто вызвать
   deposit_one: внутри неё обновления не атомарные — разверните её код здесь. */
static int dep_atomic(const problem_t *P, double *rho)
{
    #pragma omp parallel for
    for(long p = 0; p < P->np; p++){
        
        int m = P->m;
        double sx = P->x[p];
        int i = (int)sx;
        double wx = sx - i;
        int i1 = (i + 1 == m) ? 0 : i + 1;

        if (P->dim == 1) {
            #pragma omp atomic
            rho[i] += 1.0 - wx;
            #pragma omp atomic
            rho[i1] += wx;
        } 
        else {
            double sy = P->y[p];
            int j = (int)sy;
            double wy = sy - j;
            int j1 = (j + 1 == m) ? 0 : j + 1;
            #pragma omp atomic
            rho[(size_t)i * m + j] += (1.0 - wx) * (1.0 - wy);
            #pragma omp atomic
            rho[(size_t)i * m + j1] += (1.0 - wx) * wy;
            #pragma omp atomic
            rho[(size_t)i1 * m + j] += wx * (1.0 - wy);
            #pragma omp atomic
            rho[(size_t)i1 * m + j1] += wx * wy;
        }   
    }
    return 0;
}

/* 3. Приватные сетки. TODO: у каждого потока своя копия сетки (P->ng узлов),
   частицы раскладываются в неё без синхронизации, затем копии суммируются
   в rho. Слияние тоже распараллельте (по узлам). Подумайте, сколько это
   стоит памяти на вашем варианте и где копию лучше обнулять. */
static int dep_private(const problem_t *P, double *rho)
{
    int num_threads = omp_get_max_threads();
    size_t count = (size_t)num_threads * P->ng;
    double *grids = calloc(count, sizeof(*grids));

    if (grids == NULL) return 1;

    #pragma omp parallel
    {
        double *local = grids + (size_t)omp_get_thread_num() * P->ng; // указательн на сетку одного заряда

        #pragma omp for schedule(static)
        for (long p = 0; p < P->np; ++p)
            deposit_one(P, p, local); 
    }


    #pragma omp parallel for schedule(static)
    for (size_t g = 0; g < P->ng; ++g) {
        double sum = 0.0;
        for (int t = 0; t < num_threads; ++t)
            sum += grids[(size_t)t * P->ng + g];
        rho[g] += sum;
    }

    free(grids);
    return 0;
}

/* 4. Редукция по массиву (OpenMP 4.5). TODO: одна директива
   parallel for с reduction(+ : rho[:ng]). Если на вашем варианте программа
   падает с Segmentation fault — разберитесь почему (это вопрос защиты). */
static int dep_reduction(const problem_t *P, double *rho)
{
    size_t ng = P->ng;
    #pragma omp parallel for reduction(+:rho[:ng]) 
    for (long p = 0; p < P->np; ++p){
        deposit_one(P, p, rho);
    }
    return 0;

}

/* 5. (Необязательно, бонус) Своя стратегия без atomic и без копий сетки:
   например, сортировка частиц по полосам сетки и двухцветная раскраска
   полос («чётные полосы параллельно, потом нечётные»). */
static int dep_custom(const problem_t *P, double *rho)
{
    (void)P; (void)rho;
    return NOT_IMPL;
}

/* ---------- инфраструктура ---------- */
typedef int (*dep_fn)(const problem_t *, double *);
static const char *NAMES[] = {"seq", "critical", "atomic", "private", "reduction", "custom"};
static dep_fn FNS[] = {dep_seq, dep_critical, dep_atomic, dep_private, dep_reduction, dep_custom};
#define NMETH 6

static double checksum(const problem_t *P, const double *rho)
{
    double s = 0.0;                    /* «первый момент» — чувствителен к положению */
    for (size_t g = 0; g < P->ng; g++) s += (double)(g % 1000) * rho[g];
    return s / P->np;
}

static double max_diff(const problem_t *P, const double *a, const double *b)
{
    double d = 0.0;
    for (size_t g = 0; g < P->ng; g++) d = fmax(d, fabs(a[g] - b[g]));
    return d;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "использование: %s V method [N] [sigma]\n", argv[0]);
        return 2;
    }
    int V = atoi(argv[1]);
    if (V < 1 || V > 17) { fprintf(stderr, "V должен быть 1..17\n"); return 2; }
    const char *method = argv[2];
    variant_t var = VARIANTS[V];
    problem_t P = {.dim = var.dim, .m = var.m};
    P.np = (argc > 3) ? (long)atof(argv[3]) : 0;
    if (P.np <= 0) P.np = (var.dim == 1) ? 20000000L : 10000000L;
    char dist = var.dist;
    double sigma = 0.02;
    if (argc > 4) {
        sigma = atof(argv[4]);
        dist = sigma > 0 ? 'G' : 'U';
    }
    P.ng = (var.dim == 1) ? (size_t)var.m : (size_t)var.m * var.m;

    P.x = malloc(P.np * sizeof *P.x);
    P.y = (P.dim == 2) ? malloc(P.np * sizeof *P.y) : NULL;
    #pragma omp parallel for
    for (long p = 0; p < P.np; p++) {
        P.x[p] = coord(p, 0, P.m, dist, sigma);
        if (P.dim == 2) P.y[p] = coord(p, 1, P.m, dist, sigma);
    }

    double *rho = malloc(P.ng * sizeof *rho);
    double *ref = calloc(P.ng, sizeof *ref);
    int test = strcmp(method, "test") == 0, all = strcmp(method, "all") == 0;
    printf("V=%d: %dD, сетка %d%s, частиц %ld, распределение %c", V, P.dim, P.m,
           P.dim == 2 ? "^2" : "", P.np, dist);
    if (dist == 'G') printf(" (sigma=%g)", sigma);
    printf(", потоков %d\n", omp_get_max_threads());

    if (test || all) dep_seq(&P, ref);
    /* допуск: другой порядок сложения меняет младшие биты */
    double tol = 1e-12 * (double)P.np + 1e-9;
    int failed = 0, found = 0;
    for (int k = 0; k < NMETH; k++) {
        if (!test && !all && strcmp(method, NAMES[k]) != 0) continue;
        found = 1;
        memset(rho, 0, P.ng * sizeof *rho);
        double t0 = omp_get_wtime();
        int rc = FNS[k](&P, rho);
        double t = omp_get_wtime() - t0;
        if (rc == NOT_IMPL) {
            printf("%-10s не реализовано%s\n", NAMES[k], k == 5 ? " (необязательный метод)" : "");
            if (k != 5) failed |= test;
            continue;
        }
        if (rc) { printf("%-10s ошибка выполнения\n", NAMES[k]); failed = 1; continue; }
        if (test || all) {
            double d = max_diff(&P, rho, ref);
            int ok = d <= tol;
            failed |= !ok;
            printf("%-10s %8.4f с  max|rho-ref| = %.2e  %s\n", NAMES[k], t, d, ok ? "OK" : "ОШИБКА");
        } else {
            printf("%-10s %8.4f с", NAMES[k], t);
            printf("\nRESULT %.10f\nTIME %.6f\n", checksum(&P, rho), t);
        }
    }
    if (!found) { fprintf(stderr, "неизвестный метод %s\n", method); return 2; }
    free(P.x); free(P.y); free(rho); free(ref);
    return failed;
}
