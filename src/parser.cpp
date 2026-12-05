// parser.cpp — tach dong va parse dong log (tai lieu 06 §2.2–2.6, 07 §4.3–4.4, 10 §4.2–4.3).
#include <cstring>

#include "parser.hpp"

namespace logstat {

namespace {

constexpr bool is_ws(char c) noexcept { return c == ' ' || c == '\t'; }
constexpr bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }

constexpr bool is_code_char(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || is_digit(c) || c == '_';
}

constexpr bool is_id_char(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || is_digit(c) ||
           c == '_' || c == '.' || c == '-';
}

// Doc dung n chu so tai vi tri pos cua s (da biet du do dai). Sai ky tu -> false.
bool read_digits(std::string_view s, std::size_t pos, int n, int& value) noexcept {
    int v = 0;
    for (int k = 0; k < n; ++k) {
        const char c = s[pos + static_cast<std::size_t>(k)];
        if (!is_digit(c)) return false;
        v = v * 10 + (c - '0');
    }
    value = v;
    return true;
}

constexpr bool is_leap(int y) noexcept {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int days_in_month(int y, int m) noexcept {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && is_leap(y)) ? 29 : kDays[m - 1];
}

// So nam nhuan trong [1, n] (n >= 0).
constexpr std::int64_t leaps_up_to(std::int64_t n) noexcept {
    return n / 4 - n / 100 + n / 400;
}

// Token ke tiep (day ky tu khong phai SP/HT) bat dau tu i; cap nhat i. Rong neu het dong.
std::string_view next_token(std::string_view line, std::size_t& i) noexcept {
    while (i < line.size() && is_ws(line[i])) ++i;
    const std::size_t start = i;
    while (i < line.size() && !is_ws(line[i])) ++i;
    return line.substr(start, i - start);
}

bool starts_with(std::string_view s, std::string_view prefix) noexcept {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

bool valid_code(std::string_view t) noexcept {
    if (t.empty() || t.size() > 16) return false;
    for (char c : t) {
        if (!is_code_char(c)) return false;
    }
    return true;
}

bool valid_id(std::string_view t) noexcept {
    if (t.empty() || t.size() > 64) return false;
    for (char c : t) {
        if (!is_id_char(c)) return false;
    }
    return true;
}

}  // namespace

const char* reason_code(Reason r) noexcept {
    static const char* const kCodes[kReasonSlots] = {
        "OK", "E01", "E02", "E03", "E04", "E05", "E06", "E07", "E08", "E09", "E10", "E11"};
    const auto i = static_cast<int>(r);
    return (i >= 0 && i < kReasonSlots) ? kCodes[i] : "E??";
}

const char* reason_message(Reason r) noexcept {
    switch (r) {
        case Reason::Ok:                return "hop le";
        case Reason::BadTsFormat:       return "timestamp sai mau";
        case Reason::BadTsValue:        return "gia tri thoi gian khong hop le";
        case Reason::MissingLevel:      return "thieu level";
        case Reason::BadLevel:          return "level khong hop le";
        case Reason::MissingCode:       return "thieu code";
        case Reason::BadCode:           return "code khong hop le";
        case Reason::BadUser:           return "user khong hop le";
        case Reason::BadSession:        return "session khong hop le";
        case Reason::UnexpectedToken:   return "truong la hoac sai thu tu";
        case Reason::LineTooLong:       return "dong qua dai";
        case Reason::LeadingWhitespace: return "dong bat dau bang khoang trang";
    }
    return "khong ro";
}

std::string_view next_line(std::string_view buf, std::size_t& pos) noexcept {
    const std::size_t start = pos;
    const void* hit = std::memchr(buf.data() + start, '\n', buf.size() - start);
    std::size_t end;
    if (hit == nullptr) {                     // dong cuoi khong co '\n'
        end = buf.size();
        pos = buf.size();
    } else {
        end = static_cast<std::size_t>(static_cast<const char*>(hit) - buf.data());
        pos = end + 1;
    }
    if (end > start && buf[end - 1] == '\r') --end;   // \r\n tuong duong \n
    return buf.substr(start, end - start);
}

bool is_blank(std::string_view line) noexcept {
    for (char c : line) {
        if (!is_ws(c)) return false;
    }
    return true;
}

std::int64_t days_since_epoch(int year, int month, int day) noexcept {
    // Ngay truoc dau thang (nam khong nhuan): 0, 31, 59, ...
    static constexpr int kBeforeMonth[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    const std::int64_t y = year;
    std::int64_t days = 365 * (y - 1970) + (leaps_up_to(y - 1) - leaps_up_to(1969));
    days += kBeforeMonth[month - 1];
    if (month > 2 && is_leap(year)) days += 1;
    days += day - 1;
    return days;
}

Reason parse_timestamp(std::string_view t, std::int64_t& ts_ms) noexcept {
    // --- Kiem tra MAU (E01): "YYYY-MM-DDTHH:MM:SS" (19) hoac them ".mmm" (23) ---
    if (t.size() != 19 && t.size() != 23) return Reason::BadTsFormat;
    if (t[4] != '-' || t[7] != '-' || t[10] != 'T' || t[13] != ':' || t[16] != ':') {
        return Reason::BadTsFormat;
    }
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0, ms = 0;
    if (!read_digits(t, 0, 4, y) || !read_digits(t, 5, 2, mo) || !read_digits(t, 8, 2, d) ||
        !read_digits(t, 11, 2, h) || !read_digits(t, 14, 2, mi) || !read_digits(t, 17, 2, s)) {
        return Reason::BadTsFormat;
    }
    if (t.size() == 23) {
        if (t[19] != '.' || !read_digits(t, 20, 3, ms)) return Reason::BadTsFormat;
    }
    // --- Kiem tra GIA TRI (E02) ---
    if (y < 1970) return Reason::BadTsValue;
    if (mo < 1 || mo > 12) return Reason::BadTsValue;
    if (d < 1 || d > days_in_month(y, mo)) return Reason::BadTsValue;
    if (h > 23 || mi > 59 || s > 59) return Reason::BadTsValue;   // khong nhan giay nhuan 60
    // --- Doi sang mili-giay UTC ---
    const std::int64_t days = days_since_epoch(y, mo, d);
    ts_ms = (((days * 24 + h) * 60 + mi) * 60 + s) * 1000 + ms;
    return Reason::Ok;
}

bool parse_level(std::string_view t, Level& level) noexcept {
    if (t.empty()) return false;
    switch (t[0]) {                    // 5 level co chu cai dau khac nhau
        case 'D': level = Level::Debug; return t == "DEBUG";
        case 'I': level = Level::Info;  return t == "INFO";
        case 'W': level = Level::Warn;  return t == "WARN";
        case 'E': level = Level::Error; return t == "ERROR";
        case 'F': level = Level::Fatal; return t == "FATAL";
        default:  return false;
    }
}

Reason parse_line(std::string_view line, Event& ev) noexcept {
    // Thu tu kiem tra co dinh theo 06 §2.5.
    if (line.size() > kMaxLineLength) return Reason::LineTooLong;          // E10
    if (!line.empty() && is_ws(line[0])) return Reason::LeadingWhitespace; // E11

    std::size_t i = 0;
    Event out;

    std::string_view t = next_token(line, i);
    const Reason ts = parse_timestamp(t, out.ts_ms);                       // E01 / E02
    if (ts != Reason::Ok) return ts;

    t = next_token(line, i);
    if (t.empty()) return Reason::MissingLevel;                            // E03
    if (!parse_level(t, out.level)) return Reason::BadLevel;               // E04

    t = next_token(line, i);
    if (t.empty()) return Reason::MissingCode;                             // E05
    if (!valid_code(t)) return Reason::BadCode;                            // E06
    out.code = t;

    // Truong tuy chon, moi loai toi da 1 lan, thu tu user= -> session= -> msg="
    t = next_token(line, i);
    if (starts_with(t, "user=")) {
        const std::string_view id = t.substr(5);
        if (!valid_id(id)) return Reason::BadUser;                         // E07
        if (id != "-") out.user = id;
        t = next_token(line, i);
    }
    if (starts_with(t, "session=")) {
        const std::string_view id = t.substr(8);
        if (!valid_id(id)) return Reason::BadSession;                      // E08
        if (id != "-") out.session = id;
        t = next_token(line, i);
    }
    // Het dong, hoac gap msg=" (dung lai, khong phan tich msg) -> hop le.
    if (!t.empty() && !starts_with(t, "msg=\"")) return Reason::UnexpectedToken;  // E09

    ev = out;
    return Reason::Ok;
}

}  // namespace logstat
