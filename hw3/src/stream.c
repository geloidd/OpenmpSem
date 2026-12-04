/* stream.c — мини-STREAM: достижимая пропускная способность памяти.
 *
 * Ядра (как в STREAM Дж. МакКалпина):
 *   copy : c = a            16 байт на элемент
 *   scale: b = s*c          16 байт
 *   add  : c = a + b        24 байта
 *   triad: a = b + s*c      24 байта
 * Считаем байты «по STREAM» — без учёта write-allocate.
 * Каждое ядро повторяется NTIMES раз, берётся лучшее время.
 *
 *   ./stream [N]   N — элементов в массиве (по умолчанию 2^24 = 16.8 млн,
 *                   3 массива по 128 МБ: в кэш точно не помещаются)
 * Запускайте с OMP_NUM_THREADS = 1, 2, 4, ... : где полоса перестаёт расти?
 */
#include <float.h>
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#define NTIMES 10

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : (1L << 24);
    double *a = malloc(n * sizeof *a), *b = malloc(n * sizeof *b), *c = malloc(n * sizeof *c);
    const double s = 3.0;

    /* «первое касание» — параллельно и с тем же разбиением, что и в ядрах */
    #pragma omp parallel for schedule(static)
    for (long i = 0; i < n; i++) { a[i] = 1.0; b[i] = 2.0; c[i] = 0.0; }

    const char *name[4] = {"copy", "scale", "add", "triad"};
    const double bytes[4] = {16.0 * n, 16.0 * n, 24.0 * n, 24.0 * n};
    double best[4] = {DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX};

    for (int k = 0; k < NTIMES; k++) {
        double t;
        t = omp_get_wtime();
        #pragma omp parallel for schedule(static)
        for (long i = 0; i < n; i++) c[i] = a[i];
        t = omp_get_wtime() - t; if (t < best[0]) best[0] = t;

        t = omp_get_wtime();
        #pragma omp parallel for schedule(static)
        for (long i = 0; i < n; i++) b[i] = s * c[i];
        t = omp_get_wtime() - t; if (t < best[1]) best[1] = t;

        t = omp_get_wtime();
        #pragma omp parallel for schedule(static)
        for (long i = 0; i < n; i++) c[i] = a[i] + b[i];
        t = omp_get_wtime() - t; if (t < best[2]) best[2] = t;

        t = omp_get_wtime();
        #pragma omp parallel for schedule(static)
        for (long i = 0; i < n; i++) a[i] = b[i] + s * c[i];
        t = omp_get_wtime() - t; if (t < best[3]) best[3] = t;
    }

    printf("N = %ld (%.0f МБ на массив), потоков = %d\n", n, n * 8.0 / 1e6, omp_get_max_threads());
    for (int k = 0; k < 4; k++)
        printf("%-6s %9.1f ГБ/с   (%.4f с)\n", name[k], bytes[k] / best[k] / 1e9, best[k]);

    /* проверка: после NTIMES итераций значения предсказуемы */
    double ea = 1.0, eb = 2.0, ec = 0.0;
    for (int k = 0; k < NTIMES; k++) { ec = ea; eb = s * ec; ec = ea + eb; ea = eb + s * ec; }
    #define CLOSE(x, y) (fabs((x) - (y)) <= 1e-13 * fabs(y))
    int ok = CLOSE(a[n / 2], ea) && CLOSE(b[n / 3], eb) && CLOSE(c[n - 1], ec);
    printf("проверка: %s\n", ok ? "OK" : "ОШИБКА");
    printf("RESULT %.1f\nTIME %.6f\n", bytes[3] / best[3] / 1e9, best[3]);
    free(a); free(b); free(c);
    return ok ? 0 : 1;
}
