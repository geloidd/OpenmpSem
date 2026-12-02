#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 10000000L;
    double *T = malloc(n * sizeof *T);
    for (long i = 0; i < n; i++) T[i] = (i < n / 3) ? 400.0 - (double)i / n : 300.0;
    const double thr = 350.0;

    long last = -1;
    double t0 = omp_get_wtime();
    #pragma omp parallel for reduction(max : last)
    for (long i = 0; i < n; i++)
        if (T[i] > thr && i > last) last = i;
    double t1 = omp_get_wtime();

    printf("последний узел выше порога: %ld\nRESULT %ld\nTIME %.6f\n", last, last, t1 - t0);
    free(T);
    return 0;
}
