// windows.cpp — chuyen bang dem cua so thanh danh sach da sap va dinh dang thoi diem
// (tai lieu 06 §5.5, §6.1–6.2; 07 §4.7; 10 §4.8).
#include <algorithm>
#include <cstdio>

#include "parser.hpp"
#include "windows.hpp"

namespace logstat {

namespace {

bool row_less(const WindowRow& a, const WindowRow& b) noexcept {
    if (a.start_ms != b.start_ms) return a.start_ms < b.start_ms;
    return a.key < b.key;                       // theo byte
}

}  // namespace

std::vector<WindowRow> build_window_rows(const Stats& st, std::int64_t window_ms, WindowBy by) {
    std::vector<WindowRow> rows;
    if (by == WindowBy::Code) {
        rows.reserve(st.count_by_window_code.size());
        for (const auto& kv : st.count_by_window_code) {
            const std::int64_t w = kv.first.w;
            rows.push_back(WindowRow{w * window_ms, (w + 1) * window_ms, kv.first.code, kv.second});
        }
    } else {
        for (const auto& kv : st.count_by_window_level) {
            const std::int64_t w = kv.first;
            for (int i = 0; i < kLevelCount; ++i) {
                const std::uint64_t c = kv.second[static_cast<std::size_t>(i)];
                if (c == 0) continue;           // khong xuat level dem 0
                rows.push_back(WindowRow{w * window_ms, (w + 1) * window_ms,
                                         level_name(static_cast<Level>(i)), c});
            }
        }
    }
    std::sort(rows.begin(), rows.end(), row_less);   // (start, key) la duy nhat -> thu tu duy nhat
    return rows;
}

std::vector<WindowTotalRow> build_window_totals(const Stats& st, std::int64_t window_ms) {
    std::vector<WindowTotalRow> rows;
    rows.reserve(st.count_by_window_level.size());
    for (const auto& kv : st.count_by_window_level) {
        std::uint64_t total = 0;
        for (std::uint64_t c : kv.second) total += c;
        if (total == 0) continue;
        rows.push_back(WindowTotalRow{kv.first * window_ms, (kv.first + 1) * window_ms, total});
    }
    std::sort(rows.begin(), rows.end(),
              [](const WindowTotalRow& a, const WindowTotalRow& b) { return a.start_ms < b.start_ms; });
    return rows;
}

std::string format_timestamp(std::int64_t ts_ms) {
    const std::int64_t days  = floor_div(ts_ms, 86400000);
    const std::int64_t rem   = ts_ms - days * 86400000;          // 0 .. 86399999
    const int ms  = static_cast<int>(rem % 1000);
    const int sec = static_cast<int>((rem / 1000) % 60);
    const int min = static_cast<int>((rem / 60000) % 60);
    const int hr  = static_cast<int>(rem / 3600000);

    // Tim nam: uoc luong roi chinh lai bang days_since_epoch (cung cong thuc voi parser).
    int year = 1970 + static_cast<int>(days / 366);
    while (days_since_epoch(year + 1, 1, 1) <= days) ++year;
    while (year > 1970 && days_since_epoch(year, 1, 1) > days) --year;
    int month = 1;
    while (month < 12 && days_since_epoch(year, month + 1, 1) <= days) ++month;
    const int day = static_cast<int>(days - days_since_epoch(year, month, 1)) + 1;

    char out[96];   // du rong cho moi gia tri int (tranh canh bao cat chuoi cua -Wformat-truncation)
    std::snprintf(out, sizeof out, "%04d-%02d-%02dT%02d:%02d:%02d.%03d",
                  year, month, day, hr, min, sec, ms);
    return std::string(out);
}

}  // namespace logstat
