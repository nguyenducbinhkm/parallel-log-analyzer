// windows.hpp — lap danh sach ket qua cua so thoi gian tumbling (tai lieu 06 §5.5, §6.2; 10 §4.8).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "stats.hpp"

namespace logstat {

// Chieu tach so dem trong windows.csv (--window-by, quyet dinh 9.2). Config cua CLI dung kieu nay.
enum class WindowBy : std::uint8_t { Code, Level };

// Mot dong cua windows.csv: cua so [start, end) va so su kien co cung key trong cua so do.
// key la ma loi (tro vao Buffer) hoac ten level (chuoi hang, khong phu thuoc Buffer).
struct WindowRow {
    std::int64_t     start_ms = 0;
    std::int64_t     end_ms   = 0;
    std::string_view key;
    std::uint64_t    count = 0;
};

// Mot dong cua windows_total.csv.
struct WindowTotalRow {
    std::int64_t  start_ms = 0;
    std::int64_t  end_ms   = 0;
    std::uint64_t count    = 0;
};

// Cac dong windows.csv, sap theo (start tang, key tang theo byte). Chi cua so/khoa co count > 0.
std::vector<WindowRow> build_window_rows(const Stats& st, std::int64_t window_ms, WindowBy by);

// Cac dong windows_total.csv, sap theo start tang. Cua so rong khong xuat (06 §5.5).
std::vector<WindowTotalRow> build_window_totals(const Stats& st, std::int64_t window_ms);

// Mili-giay UTC -> "YYYY-MM-DDTHH:MM:SS.mmm" (23 ky tu, 06 §6.1). Nghich dao cua parse_timestamp.
// Mien hop le: 1970-01-01T00:00:00.000 .. 9999-12-31T23:59:59.999.
std::string format_timestamp(std::int64_t ts_ms);

}  // namespace logstat
