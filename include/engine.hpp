// engine.hpp — giao dien cac engine xu ly (tai lieu 12 §3, §6).
//
// File thuoc phan cua Binh theo bang phan cong. Sang tao truoc phan run_seq (chuc nang C7)
// de chay duoc ban tuan tu; Binh bo sung run_par (va co the doi sang nhan Config) — giu nguyen
// ngu nghia cua run_seq vi ban song song duoc so sanh voi no.
#pragma once

#include <cstddef>
#include <cstdint>

#include "buffer.hpp"
#include "stats.hpp"

namespace logstat {

// Ban tuan tu (baseline, tai lieu 10): xu ly toan bo [base, size) cua buffer trong MOT luong,
// khong vao vung OpenMP nao. Ket qua la chuan de so voi ban song song.
//   window_ms    : do dai cua so W (ms), > 0
//   max_warnings : so canh bao malformed giu lai (--max-warnings)
Stats run_seq(const Buffer& buf, std::int64_t window_ms, std::size_t max_warnings);

}  // namespace logstat
