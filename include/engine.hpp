#pragma once

#include <cstddef>
#include <cstdint>

#include "buffer.hpp"
#include "stats.hpp"

namespace logstat {

struct Config;
struct PhaseTimes;

// Ban tuan tu: xu ly toan bo [base, size) trong mot luong, khong vao vung OpenMP.
// Ket qua la chuan de so voi ban song song.
Stats run_seq(const Buffer& buf, std::int64_t window_ms, std::size_t max_warnings);

// Thong tin thuc te cua lan chay song song.
struct ParInfo {
    int           threads_used = 0;
    std::uint64_t chunks = 0;
};

// Ban song song: chia chunk theo dau dong, moi luong dem vao Stats rieng, sau barrier gop theo cay
// (log2(p) vong, cac cap trong mot vong gop song song).
// Ghi thoi gian vao times.parse_count_seconds va times.merge_seconds.
Stats run_par(const Buffer& buf, const Config& cfg, PhaseTimes& times, ParInfo& info);

}  // namespace logstat
