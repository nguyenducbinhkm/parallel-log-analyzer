#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "windows.hpp"

namespace logstat {

enum class Mode { Sequential, Parallel };

struct Config {
    std::string   input;
    std::string   out_dir = "out";
    Mode          mode = Mode::Parallel;
    int           threads = 0;                 // 0 = omp_get_max_threads()
    bool          threads_given = false;
    std::size_t   chunks_per_thread = 1;
    std::uint64_t chunk_bytes = 0;             // 0 = tu tinh tu so luong va chunks_per_thread
    std::size_t   k = 10;
    std::int64_t  window_ms = 60000;
    WindowBy      window_by = WindowBy::Code;
    std::string   format = "all";              // csv | json | all | none
    std::size_t   max_warnings = 10;
    bool          quiet = false;

    std::string   bench_append;                // rong = khong ghi dong benchmark
    int           bench_rep = 0;
    std::string   bench_cache = "unknown";     // cold | warm | unknown
    std::string   bench_tag;

    bool          show_help = false;
    bool          show_version = false;
};

// Doc tham so dong lenh. Loi -> false, error chua thong bao (khong dau), chuong trinh thoat ma 2.
bool parse_args(int argc, const char* const* argv, Config& config, std::string& error);

// "500ms", "30s", "1m", "1h", "1d" -> mili-giay. Sai dang -> false.
bool parse_duration(const std::string& text, std::int64_t& ms);

const char* usage_text() noexcept;

}  // namespace logstat
