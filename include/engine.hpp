#pragma once

#include <cstddef>
#include <cstdint>

#include "buffer.hpp"
#include "stats.hpp"

namespace logstat {

struct Config;
struct PhaseTimes;

// Ban tuan tu (baseline): xu ly toan bo [base, size) cua buffer trong MOT luong,
// khong vao vung OpenMP nao. Ket qua la chuan de so voi ban song song.
//   window_ms    : do dai cua so W (ms), > 0
//   max_warnings : so canh bao malformed giu lai (--max-warnings)
Stats run_seq(const Buffer& buf, std::int64_t window_ms, std::size_t max_warnings);

// Cau hinh cho 2 chuong trinh tuan tu va song song
Stats run_seq(const Buffer& buf, const Config& cfg, PhaseTimes& times);
Stats run_par(const Buffer& buf, const Config& cfg, PhaseTimes& times);

}  // namespace logstat