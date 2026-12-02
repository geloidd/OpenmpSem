#include <omp.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 1000000L;
    double *data = malloc(n * sizeof *data);
    atomic_int ready = 0;
    double sum = 0.0;

    double t0 = omp_get_wtime();
    #pragma omp parallel num_threads(2)
    {
        int me = omp_get_thread_num(), nt = omp_get_num_threads();
        if (me == 0) {
            for (long i = 0; i < n; i++) data[i] = (double)i;  
            atomic_store_explicit(&ready, 1, memory_order_release);
        }
        if (me == 1 || nt == 1) {
            while (!atomic_load_explicit(&ready, memory_order_acquire)) {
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
