/* hunt4.c — «охота на гонки», фрагмент 4.
 *
 * Задача: «Центрируй поле (вычти среднее) параллельно и как можно быстрее».
 * Пояснение автора: «Среднее считает один поток в single. Добавим nowait,
 * чтобы остальные потоки не простаивали на барьере, — это ускорит код».
 *
 * После центрирования среднее должно быть 0.
 *   ./hunt4 [n]
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 10000000L;
    double *u = malloc(n * sizeof *u);
    for (long i = 0; i < n; i++) u[i] = 5.0 + sin(0.001 * i);

    double mean = 0.0;
    double t0 = omp_get_wtime();
    #pragma omp parallel
    {
        #pragma omp single nowait
        {
            double s = 0.0;
            for (long i = 0; i < n; i++) s += u[i];
            mean = s / n;
        }
        #pragma omp for
        for (long i = 0; i < n; i++)
            u[i] -= mean;
    }
    double t1 = omp_get_wtime();

    double check = 0.0;
    for (long i = 0; i < n; i++) check += u[i];
    check /= n;
    printf("среднее после центрирования: %.3e\nRESULT %.10f\nTIME %.6f\n", check, fabs(check), t1 - t0);
    free(u);
    return 0;
}
