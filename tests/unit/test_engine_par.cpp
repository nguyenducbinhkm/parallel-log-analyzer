#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "buffer.hpp"
#include "config.hpp"
#include "engine.hpp"
#include "test_harness.hpp"
#include "timer.hpp"

using namespace logstat;
namespace fs = std::filesystem;

namespace {

std::vector<std::string> test_files() {
    std::vector<std::string> v;
    for (const auto& e : fs::directory_iterator(LOGSTAT_TEST_DATA_DIR)) {
        if (e.path().extension() == ".log") v.push_back(e.path().string());
    }
    return v;
}

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

Stats par(const Buffer& b, int threads, std::size_t cpt, std::uint64_t chunk_bytes, ParInfo* out = nullptr) {
    Config c;
    c.threads = threads;
    c.chunks_per_thread = cpt;
    c.chunk_bytes = chunk_bytes;
    c.window_ms = 60000;
    c.max_warnings = 10;
    PhaseTimes t;
    ParInfo info;
    Stats s = run_par(b, c, t, info);
    if (out) *out = info;
    return s;
}

}  // namespace

TEST(par_bang_seq_moi_file_moi_cau_hinh) {
    int bad = 0, total = 0;
    for (const auto& f : test_files()) {
        for (int bom = 0; bom < 2; ++bom) {
            const std::string s = (bom ? std::string("\xEF\xBB\xBF") : std::string()) + read_text(f);
            const Buffer b(std::vector<char>(s.begin(), s.end()));
            const Stats seq = run_seq(b, 60000, 10);
            for (int t : {1, 2, 3, 4, 5, 6, 7, 8}) {   // ca so luong le / khong phai luy thua 2 cho gop cay
                for (std::size_t cpt : {std::size_t{1}, std::size_t{4}}) {
                    ++total;
                    if (par(b, t, cpt, 0) != seq) {
                        ++bad;
                        std::printf("    khac: %s bom=%d threads=%d cpt=%zu\n", f.c_str(), bom, t, cpt);
                    }
                }
                for (std::uint64_t cb : {1u, 7u, 64u}) {
                    ++total;
                    if (par(b, t, 1, cb) != seq) {
                        ++bad;
                        std::printf("    khac: %s bom=%d threads=%d chunk-bytes=%llu\n", f.c_str(), bom, t,
                                    static_cast<unsigned long long>(cb));
                    }
                }
            }
        }
    }
    CHECK(total > 0);
    CHECK_EQ(bad, 0);
}

TEST(par_lap_lai_on_dinh) {
    const Buffer b = read_file(std::string(LOGSTAT_TEST_DATA_DIR) + "/t10_chunk_boundaries.log");
    const Stats first = par(b, 4, 4, 0);
    int diff = 0;
    for (int i = 0; i < 20; ++i) diff += par(b, 4, 4, 0) != first ? 1 : 0;
    CHECK_EQ(diff, 0);
}

TEST(par_nhieu_luong_hon_so_dong) {
    const Buffer b = read_file(std::string(LOGSTAT_TEST_DATA_DIR) + "/t11_few_lines.log");
    ParInfo info;
    const Stats s = par(b, 8, 1, 0, &info);
    CHECK(s == run_seq(b, 60000, 10));
    CHECK_EQ(info.threads_used, 8);
    CHECK(info.chunks <= 3);
}

TEST(par_file_rong) {
    const Buffer b;
    const Stats s = par(b, 4, 1, 0);
    CHECK(s == run_seq(b, 60000, 10));
}
