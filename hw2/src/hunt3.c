/* hunt3.c — «охота на гонки», фрагмент 3.
 *
 * Задача: «Найди номер последнего узла сетки, где температура превышает
 * порог, и распараллель поиск».
 * Пояснение автора: «Нам нужно значение переменной после цикла, поэтому
 * используем lastprivate — он копирует значение из последней итерации».
 *
 *   ./hunt3 [n]
 */
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 10000000L;
    double *T = malloc(n * sizeof *T);
    /* профиль температуры: горячая область в первой трети отрезка */
    for (long i = 0; i < n; i++) T[i] = (i < n / 3) ? 400.0 - (double)i / n : 300.0;
    const double thr = 350.0;

    long last = -1;
    double t0 = omp_get_wtime();
    #pragma omp parallel for lastprivate(last)
    for (long i = 0; i < n; i++)
        if (T[i] > thr) last = i;
        
    double t1 = omp_get_wtime();

    printf("последний узел выше порога: %ld\nRESULT %ld\nTIME %.6f\n", last, last, t1 - t0);
    free(T);
    return 0;
}
