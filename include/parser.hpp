// parser.hpp — tach dong va parse mot dong log (tai lieu 06 §2, 07 §4.3–4.4, 10 §4.2–4.3).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "event.hpp"

namespace logstat {

// Do dai toi da cua mot dong logic (khong tinh LF/CRLF) — 06 §2.2, quyet dinh 9.8.
inline constexpr std::size_t kMaxLineLength = 4096;

// Ket qua parse. Gia tri so = so thu tu ma loi, dung lam chi so
// malformed_by_reason[12] (chi so 1..11, 0 = Ok) — 06 §2.6, 09 §3.5.
enum class Reason : std::uint8_t {
    Ok                = 0,
    BadTsFormat       = 1,   // E01
    BadTsValue        = 2,   // E02
    MissingLevel      = 3,   // E03
    BadLevel          = 4,   // E04
    MissingCode       = 5,   // E05
    BadCode           = 6,   // E06
    BadUser           = 7,   // E07
    BadSession        = 8,   // E08
    UnexpectedToken   = 9,   // E09
    LineTooLong       = 10,  // E10
    LeadingWhitespace = 11,  // E11
};

inline constexpr int kReasonSlots = 12;   // kich thuoc mang dem theo ma loi

// "E01".."E11" ("OK" cho Reason::Ok).
const char* reason_code(Reason r) noexcept;
// Mo ta ngan khong dau dung trong canh bao stderr (06 §2.6, §8.6).
const char* reason_message(Reason r) noexcept;

// Lay dong ke tiep bat dau tai pos trong buf (toan bo buffer).
// Truoc: pos < buf.size() va pos la dau mot dong.
// Sau:   tra ve noi dung dong (khong gom '\n', da bo mot '\r' cuoi neu co);
//        pos tro ngay sau '\n' (hoac = buf.size() neu dong cuoi khong co '\n').
// Luon tim '\n' toi cuoi buf, khong dung o bien chunk (10 §4.2).
std::string_view next_line(std::string_view buf, std::size_t& pos) noexcept;

// Dong rong hoac chi gom dau cach / tab.
bool is_blank(std::string_view line) noexcept;

// So ngay tu 1970-01-01 den ngay y-m-d (lich Gregory). y >= 1970.
std::int64_t days_since_epoch(int year, int month, int day) noexcept;

// Parse token timestamp "YYYY-MM-DDTHH:MM:SS[.mmm]" (khong hau to mui gio).
// Tra ve Ok (ghi ts_ms), BadTsFormat (sai mau) hoac BadTsValue (dung mau, sai gia tri).
Reason parse_timestamp(std::string_view token, std::int64_t& ts_ms) noexcept;

// Parse level chinh xac (phan biet hoa/thuong).
bool parse_level(std::string_view token, Level& level) noexcept;

// Parse mot dong khong trong (da qua is_blank). Kiem tra theo dung thu tu 06 §2.5
// de moi dong chi co mot ma loi duy nhat. Ok -> ev duoc ghi day du.
Reason parse_line(std::string_view line, Event& ev) noexcept;

}  // namespace logstat
