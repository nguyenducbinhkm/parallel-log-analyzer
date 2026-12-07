// engine_seq.cpp — engine tuan tu (tai lieu 10 §1–2, §4.5; 12 §3, §5 buoc 4).
#include "engine.hpp"

namespace logstat {

Stats run_seq(const Buffer& buf, std::int64_t window_ms, std::size_t max_warnings) {
    Stats st(max_warnings);
    // Ban tuan tu = truong hop rieng M = 1 chunk, p = 1 luong cua ban song song:
    // goi process_buffer mot lan cho toan bo du lieu sau BOM.
    process_buffer(buf.view(), buf.base(), buf.size(), window_ms, st);
    return st;   // tra ve theo gia tri: tu dong di chuyen (move), khong sao chep bang bam
}

}  // namespace logstat
