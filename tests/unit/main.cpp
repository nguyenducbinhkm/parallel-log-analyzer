// main.cpp cua unit_tests: chay moi ca da dang ky bang TEST(...), in bang ket qua.
// Tham so tuy chon: mot chuoi con -> chi chay cac ca co ten chua chuoi do.
//   unit_tests            chay tat ca
//   unit_tests parse      chi chay cac ca co "parse" trong ten
// Ma thoat: 0 neu moi ca dat, 1 neu co ca that bai.
#include <cstdio>
#include <cstring>
#include <exception>

#include "test_harness.hpp"

int main(int argc, char** argv) {
    const char* filter = (argc > 1) ? argv[1] : nullptr;

    int run = 0, failed = 0;
    for (const auto& tc : testh::registry()) {
        if (filter != nullptr && std::strstr(tc.name, filter) == nullptr) continue;
        ++run;
        testh::current_failures() = 0;
        try {
            tc.fn();
        } catch (const std::exception& e) {
            testh::report_failure(__FILE__, __LINE__,
                                  std::string("ngoai le: ") + e.what());
        } catch (...) {
            testh::report_failure(__FILE__, __LINE__, "ngoai le khong ro loai");
        }
        const bool ok = (testh::current_failures() == 0);
        if (!ok) ++failed;
        std::printf("[%s] %s\n", ok ? "DAT     " : "KHONG DAT", tc.name);
    }

    std::printf("\nTong: %d ca, %d dat, %d khong dat\n", run, run - failed, failed);
    if (run == 0) std::printf("(Chua co ca kiem thu nao.)\n");
    return failed == 0 ? 0 : 1;
}
