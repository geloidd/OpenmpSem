#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 20000000L;
    long hits = 0;

    double t0 = omp_get_wtime();
    #pragma omp parallel reduction(+:hits)
    {
        // 12345u - произвольное базовое число, взял из hunt2.c
        unsigned int seed = 12345u + (unsigned int)omp_get_thread_num(); // создание seed на каждом потоке
        #pragma omp for
        for (long i = 0; i < n; i++) {
            double x = (double)rand_r(&seed) / RAND_MAX;
            double y = (double)rand_r(&seed) / RAND_MAX;
            if (y <= exp(-x * x)) hits++;
        }
    }
    double t1 = omp_get_wtime();
    double est = (double)hits / n;
    printf("оценка %.6f (точно 0.746824)\nRESULT %.8f\nTIME %.6f\n", est, est, t1 - t0);
    return 0;
}
