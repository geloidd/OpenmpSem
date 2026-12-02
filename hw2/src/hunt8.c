/* hunt8.c — «охота на гонки», фрагмент 8.
 *
 * Задача: «Вычисли поток тепла q = -k grad T и его модуль, распараллель,
 * убери лишние барьеры».
 * Пояснение автора: «Оба цикла имеют одинаковые границы и schedule(static),
 * поэтому каждый поток во втором цикле обрабатывает те же индексы, что и
 * в первом. Значит, барьер между ними не нужен, и мы ставим nowait».
 *
 *   ./hunt8 [n]
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 10000000L;
    double h = 1.0 / n, k = 2.5;
    double *qx = malloc(n * sizeof *qx), *qy = malloc(n * sizeof *qy), *qm = malloc(n * sizeof *qm);

    double t0 = omp_get_wtime();
    #pragma omp parallel default(none) shared(qx, qy, qm, n, h, k)
    {
        #pragma omp for schedule(static) nowait
        for (long i = 0; i < n; i++) {
            double x = (i + 0.5) * h;
            qx[i] = -k * 2.0 * x;          /* T = x^2 - y^2 вдоль y = x */
            qy[i] = k * 2.0 * x;
        }
        #pragma omp for schedule(static)
        for (long i = 0; i < n; i++)
            qm[i] = sqrt(qx[i] * qx[i] + qy[i] * qy[i]);
    }
    double t1 = omp_get_wtime();

    double s = 0.0;
    for (long i = 0; i < n; i++) s += qm[i];
    s *= h;                                /* интеграл |q| по x: k*2*sqrt(2)*1/2 */
    printf("интеграл |q| = %.10f (точно %.10f)\nRESULT %.10f\nTIME %.6f\n", s, k * sqrt(2.0), s, t1 - t0);
    free(qx); free(qy); free(qm);
    return 0;
}
