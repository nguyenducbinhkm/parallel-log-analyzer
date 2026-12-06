// stats.hpp — ket qua dem va cac phep xu ly tren no (tai lieu 06 §5, 09 §3.4–3.5, 10 §4.4–4.6).
//
// Day la giao dien chung giua ban tuan tu (Sang) va ban song song (Binh):
//   - process_buffer(buf, begin, end, W, stats): xu ly moi dong BAT DAU trong [begin, end)
//   - merge_stats(dst, src): cong moi truong cua src vao dst (ket hop + giao hoan)
// Ban tuan tu goi process_buffer mot lan cho [base, size); ban song song goi cho tung chunk
// voi Stats rieng cua moi luong, roi gop bang merge_stats.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "event.hpp"
#include "parser.hpp"

namespace logstat {

// Khoa (cua so, ma loi) cho thong ke cua so theo code (09 §3.4).
struct WinKey {
    std::int64_t     w = 0;      // chi so cua so = floor_div(ts_ms, W)
    std::string_view code;

    bool operator==(const WinKey& o) const noexcept { return w == o.w && code == o.code; }
};

struct WinKeyHash {
    std::size_t operator()(const WinKey& k) const noexcept {
        const std::size_t h1 = std::hash<std::int64_t>{}(k.w);
        const std::size_t h2 = std::hash<std::string_view>{}(k.code);
        // Ket hop hai gia tri bam (kieu boost::hash_combine): xac dinh, phan tan tot.
        return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
};

// Mot canh bao dong sai dinh dang: offset byte dau dong (tinh tu byte 0 cua file) + ma loi.
struct Warning {
    std::uint64_t offset = 0;
    Reason        reason = Reason::Ok;

    bool operator==(const Warning& o) const noexcept {
        return offset == o.offset && reason == o.reason;
    }
};

using CountMap = std::unordered_map<std::string_view, std::uint64_t>;

struct Stats {
    // Gioi han so canh bao giu lai (giu cac canh bao co offset NHO NHAT) — --max-warnings.
    std::size_t max_warnings = 10;

    // --- Nhom dem dong (06 §5.2) ---
    std::uint64_t physical_lines  = 0;
    std::uint64_t blank_lines     = 0;
    std::uint64_t total_lines     = 0;   // khong tinh dong trong
    std::uint64_t valid_events    = 0;
    std::uint64_t malformed_lines = 0;
    std::array<std::uint64_t, kReasonSlots> malformed_by_reason{};   // chi so 1..11 = E01..E11

    // --- Nhom dem theo khoa (06 §5.3) ---
    std::array<std::uint64_t, kLevelCount> count_by_level{};
    CountMap count_by_code;
    CountMap count_by_user;
    CountMap count_by_session;
    std::uint64_t events_without_user    = 0;
    std::uint64_t events_without_session = 0;

    // --- Cua so thoi gian (06 §5.5) ---
    // Dem ca hai chieu; --window-by chi chon chieu nao duoc XUAT.
    // count_by_window_level con cho ra windows_total[w] = tong 5 level.
    std::unordered_map<WinKey, std::uint64_t, WinKeyHash> count_by_window_code;
    std::unordered_map<std::int64_t, std::array<std::uint64_t, kLevelCount>> count_by_window_level;

    // ts nho nhat / lon nhat cua su kien hop le (chi co nghia khi valid_events > 0).
    std::int64_t min_ts = std::numeric_limits<std::int64_t>::max();
    std::int64_t max_ts = std::numeric_limits<std::int64_t>::min();

    // Toi da max_warnings canh bao, luon sap theo offset tang dan.
    std::vector<Warning> warnings;

    Stats() = default;
    explicit Stats(std::size_t max_warn) : max_warnings(max_warn) {}
};

// So sanh day du hai Stats (moi truong, moi bang bam theo noi dung) — dung de kiem tra
// ket qua song song == tuan tu.
bool operator==(const Stats& a, const Stats& b);
inline bool operator!=(const Stats& a, const Stats& b) { return !(a == b); }

// Chia lay san (lam tron ve -vo cung), b > 0 (06 §1).
constexpr std::int64_t floor_div(std::int64_t a, std::int64_t b) noexcept {
    std::int64_t q = a / b;
    if ((a % b != 0) && (a < 0)) --q;
    return q;
}

// Cap nhat moi bo dem cho mot su kien hop le. window_ms = W > 0.
void update_counts(Stats& st, const Event& ev, std::int64_t window_ms);

// Ghi nhan mot canh bao, giu toi da st.max_warnings canh bao offset nho nhat.
void add_warning(Stats& st, std::uint64_t offset, Reason reason);

// Xu ly moi dong BAT DAU trong [begin, end) cua buf (toan bo buffer, ke ca BOM).
// Truoc: begin la dau mot dong (hoac = buf.size()), begin <= end <= buf.size().
// Sau:   moi dong do duoc dem dung mot lan vao st (dong cuoi co the vuot qua end).
void process_buffer(std::string_view buf, std::size_t begin, std::size_t end,
                    std::int64_t window_ms, Stats& st);

// dst += src cho moi truong. Phep gop ket hop va giao hoan (09 §3.5).
void merge_stats(Stats& dst, const Stats& src);

// Kiem tra cac bat bien I1, I2, I3, I5, I6, I7 va min/max (06 §5.8).
// Tra ve danh sach vi pham (rong = dung).
std::vector<std::string> check_invariants(const Stats& st);

}  // namespace logstat
