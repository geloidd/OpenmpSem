/* hunt1.c — «охота на гонки», фрагмент 1.
 *
 * Задача: «Распараллель вычисление интеграла по формуле Симпсона на OpenMP».
 * Пояснение автора: «Используем reduction для суммы — это гарантирует отсутствие
 * гонок данных. Переменные x и fx объявлены заранее для читаемости».
 *
 * Задание: есть ли здесь ошибка? Докажите (TSan / тест / контрпример) и исправьте.
 *   ./hunt1 [n]
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

static double f(double x) { return exp(-x * x) * cos(3.0 * x); }

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 20000000L;   /* чётное */
    double a = 0.0, b = 2.0, h = (b - a) / n;
    double x, fx, sum = 0.0;

    double t0 = omp_get_wtime();
    #pragma omp parallel for reduction(+ : sum)
    for (long i = 1; i < n; i++) {
        x = a + i * h;
        fx = f(x);
        sum += (i % 2 ? 4.0 : 2.0) * fx;
    }
    double I = (f(a) + sum + f(b)) * h / 3.0;
    double t1 = omp_get_wtime();

    printf("I = %.15f\nRESULT %.15f\nTIME %.6f\n", I, I, t1 - t0);
    return 0;
}
