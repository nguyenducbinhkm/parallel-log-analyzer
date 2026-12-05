// event.hpp — mot su kien log da parse thanh cong (tai lieu 06 §2.3, 09 §3.3).
#pragma once

#include <cstdint>
#include <string_view>

namespace logstat {

// 5 muc do, gia tri dung lam chi so mang count_by_level[5] (09 §3.5).
enum class Level : std::uint8_t {
    Debug = 0,
    Info  = 1,
    Warn  = 2,
    Error = 3,
    Fatal = 4,
};

inline constexpr int kLevelCount = 5;

// Ten level dung nhu trong file log (chu hoa).
constexpr std::string_view level_name(Level lv) {
    switch (lv) {
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO";
        case Level::Warn:  return "WARN";
        case Level::Error: return "ERROR";
        case Level::Fatal: return "FATAL";
    }
    return "";
}

// Su kien hop le. code/user/session la string_view tro vao Buffer (khong sao chep),
// nen Buffer phai song lau hon moi Event/Stats dung chung (09 §2).
// user/session rong = khong co (gia tri "-" hoac vang mat trong dong log).
struct Event {
    std::int64_t     ts_ms = 0;            // mili-giay tu 1970-01-01T00:00:00.000 UTC
    Level            level = Level::Info;
    std::string_view code;
    std::string_view user;
    std::string_view session;
};

}  // namespace logstat
