// omp_check: kiem tra moi truong OpenMP truoc khi build va do logstat.
// In phien ban OpenMP, so luong toi da, so lo xu ly va thu tao nhom luong.
// Ma thoat: 0 = nhom luong tao du so luong mong doi, 1 = khong du / khong co OpenMP.
#include <cstdio>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

int main() {
#ifndef _OPENMP
    std::printf("LOI: chuong trinh khong duoc bien dich voi OpenMP (thieu -fopenmp).\n");
    return 1;
#else
    const int max_threads = omp_get_max_threads();
    const int num_procs   = omp_get_num_procs();

    std::printf("_OPENMP            = %d\n", _OPENMP);
    std::printf("omp_get_num_procs  = %d\n", num_procs);
    std::printf("omp_get_max_threads= %d\n", max_threads);

    // Moi luong ghi vao o rieng cua minh -> khong co ghi chung, khong can khoa.
    std::vector<int> seen(static_cast<std::size_t>(max_threads), 0);
    int team_size = 0;

#pragma omp parallel default(none) shared(seen, team_size)
    {
        const int tid = omp_get_thread_num();
        if (tid < static_cast<int>(seen.size())) {
            seen[static_cast<std::size_t>(tid)] = 1;
        }
#pragma omp single
        team_size = omp_get_num_threads();
    }   // barrier ngam cuoi vung parallel: moi luong da ghi xong

    int distinct = 0;
    for (int v : seen) distinct += v;

    std::printf("so luong trong nhom= %d\n", team_size);
    std::printf("so luong da chay   = %d\n", distinct);

    if (team_size != max_threads || distinct != max_threads) {
        std::printf("CANH BAO: so luong thuc te khac omp_get_max_threads().\n");
        return 1;
    }
    std::printf("OK: OpenMP hoat dong voi %d luong.\n", team_size);
    return 0;
#endif
}
