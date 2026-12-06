/* overhead.c — цена конструкций OpenMP (по мотивам микробенчмарков EPCC).
 *
 * Измеряем среднее время одной операции в микросекундах:
 *   parallel   — открыть и закрыть пустой параллельный регион (fork + join);
 *   for        — пустой omp for внутри региона (раздача итераций + барьер);
 *   barrier    — один барьер;
 *   single     — single (с неявным барьером);
 *   critical   — вход/выход в critical (каждый поток);
 *   atomic     — atomic update общей переменной (каждый поток).
 *
 *   ./overhead [reps]        (по умолчанию 20000)
 * Запускайте с OMP_NUM_THREADS = 2, 4, 8 и сравнивайте.
 */
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    int reps = (argc > 1) ? atoi(argv[1]) : 20000;
    int nt = omp_get_max_threads();
    volatile double sink = 0.0;
    double t0, t;

    /* прогрев: первый регион создаёт пул потоков */
    #pragma omp parallel
    { if (omp_get_thread_num() < 0) sink = 1; }

    t0 = omp_get_wtime();
    for (int r = 0; r < reps; r++) {
        #pragma omp parallel
        { if (omp_get_thread_num() < 0) sink = 1; }
    }
    t = omp_get_wtime() - t0;
    printf("потоков %d\n", nt);
    printf("parallel  %8.3f мкс\n", t / reps * 1e6);

    t0 = omp_get_wtime();
    #pragma omp parallel
    for (int r = 0; r < reps; r++) {
        #pragma omp for
        for (int i = 0; i < nt; i++)
            if (i < 0) sink = 1;
    }
    t = omp_get_wtime() - t0;
    printf("for       %8.3f мкс\n", t / reps * 1e6);

    t0 = omp_get_wtime();
    #pragma omp parallel
    for (int r = 0; r < reps; r++) {
        #pragma omp barrier
    }
    t = omp_get_wtime() - t0;
    printf("barrier   %8.3f мкс\n", t / reps * 1e6);

    t0 = omp_get_wtime();
    #pragma omp parallel
    for (int r = 0; r < reps; r++) {
        #pragma omp single
        sink += 1.0;
    }
    t = omp_get_wtime() - t0;
    printf("single    %8.3f мкс\n", t / reps * 1e6);

    double acc = 0.0;
    t0 = omp_get_wtime();
    #pragma omp parallel
    for (int r = 0; r < reps; r++) {
        #pragma omp critical
        acc += 1.0;
    }
    t = omp_get_wtime() - t0;
    printf("critical  %8.3f мкс (на поток, %d потоков в очереди)\n", t / reps * 1e6, nt);

    acc = 0.0;
    t0 = omp_get_wtime();
    #pragma omp parallel
    for (int r = 0; r < reps; r++) {
        #pragma omp atomic
        acc += 1.0;
    }
    t = omp_get_wtime() - t0;
    printf("atomic    %8.3f мкс (на поток)\n", t / reps * 1e6);
    printf("контроль: %.0f = %d\n", acc, reps * nt);
    return 0;
}
