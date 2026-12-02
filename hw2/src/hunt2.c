/* hunt2.c — «охота на гонки», фрагмент 2.
 *
 * Задача: «Распараллель оценку интеграла методом Монте-Карло».
 * Пояснение автора: «Функция rand() в glibc потокобезопасна, поэтому её можно
 * вызывать из нескольких потоков. Счётчик попаданий суммируется через
 * reduction, так что код корректен и масштабируется линейно».
 *
 * Оценивается площадь под кривой y = exp(-x^2) на [0, 1] (точно 0.746824...).
 *   ./hunt2 [n]
 */

#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 20000000L;
    long hits = 0;
    srand(12345);

    double t0 = omp_get_wtime();
    #pragma omp parallel for reduction(+ : hits)
    for (long i = 0; i < n; i++) {
        double x = (double)rand() / RAND_MAX;
        double y = (double)rand() / RAND_MAX;
        if (y <= exp(-x * x)) hits++;
    }
    double t1 = omp_get_wtime();

    double est = (double)hits / n;
    printf("оценка %.6f (точно 0.746824)\nRESULT %.8f\nTIME %.6f\n", est, est, t1 - t0);
    return 0;
}
