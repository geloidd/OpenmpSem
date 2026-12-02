/* hunt5.c — «охота на гонки», фрагмент 5.
 *
 * Задача: «Вычисли функцию на сетке и её производную центральной
 * разностью, распараллель и убери лишнюю синхронизацию».
 * Пояснение автора: «Между циклами добавлен nowait: второй цикл использует
 * результаты первого, но при schedule(static) итерации распределяются
 * одинаково, поэтому каждый поток читает уже посчитанные им значения».
 *
 *   ./hunt5 [n]     — печатает max|f' - cos|
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 10000000L;
    double h = 10.0 / (n - 1);
    double *f = malloc(n * sizeof *f), *df = malloc(n * sizeof *df);

    double t0 = omp_get_wtime();
    #pragma omp parallel
    {
        #pragma omp for schedule(static) nowait
        for (long i = 0; i < n; i++)
            f[i] = sin(i * h);

        #pragma omp for schedule(static)
        for (long i = 1; i < n - 1; i++)
            df[i] = (f[i + 1] - f[i - 1]) / (2.0 * h);
    }
    double t1 = omp_get_wtime();

    double err = 0.0;
    for (long i = 1; i < n - 1; i++) err = fmax(err, fabs(df[i] - cos(i * h)));
    printf("max|f' - cos| = %.3e\nRESULT %.6e\nTIME %.6f\n", err, err, t1 - t0);
    free(f); free(df);
    return 0;
}
