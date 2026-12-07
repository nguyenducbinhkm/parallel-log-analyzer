#include <cstdio>
#ifdef _OPENMP
#include <omp.h>
#endif

// xem đã thực sư bật openMP lên chưa
int main()
{
#ifdef _OPENMP
    std::printf("_OPENMP=%d processors=%d max_threads=%d tick=%.9g\n",
                _OPENMP, omp_get_num_procs(), omp_get_max_threads(),
                omp_get_wtick());

#pragma omp parallel
    {
#pragma omp critical
        std::printf("thread=%d/%d\n",
                    omp_get_thread_num(), omp_get_num_threads());
    }
#else
    std::puts("OpenMP is not enabled; compile with -fopenmp");
    return 1;
#endif
    return 0;
}
