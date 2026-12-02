/* hunt7.c — «охота на гонки», фрагмент 7.
 *
 * Задача: «Поток 0 готовит граничные данные, поток 1 их использует.
 * Барьер слишком дорогой — сделай синхронизацию легче».
 * Пояснение автора: «Заменим барьер на флаг готовности. Директива flush
 * гарантирует, что изменения флага видны другому потоку, поэтому
 * этот приём корректен и быстрее барьера».
 *
 *   ./hunt7 [n]    — потребитель печатает сумму, должна быть n*(n-1)/2
 */
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 1000000L;
    double *data = malloc(n * sizeof *data);
    int ready = 0;
    double sum = 0.0;

    double t0 = omp_get_wtime();
    #pragma omp parallel num_threads(2)
    {
        int me = omp_get_thread_num(), nt = omp_get_num_threads();
        if (me == 0) {
            for (long i = 0; i < n; i++) data[i] = (double)i;   /* производитель */
            ready = 1;
            #pragma omp flush(ready)
        }
        if (me == 1 || nt == 1) {
            int r = 0;
            while (!r) {                                       /* потребитель */
                #pragma omp flush(ready)
                r = ready;
            }
            double s = 0.0;
            for (long i = 0; i < n; i++) s += data[i];
            sum = s;
        }
    }
    double t1 = omp_get_wtime();

    printf("сумма %.0f (ожидалось %.0f)\nRESULT %.1f\nTIME %.6f\n",
           sum, (double)n * (n - 1) / 2, sum, t1 - t0);
    free(data);
    return 0;
}
