// loggen_core.hpp — bo sinh log tong hop (synthetic) co seed (tai lieu 06 §4, 14).
//
// Tach phan sinh du lieu (thu vien loggencore) khoi ham main (tools/loggen.cpp) de kiem thu don vi
// goi truc tiep. Bo sinh KHONG dung ma cua logstat (parser, format_timestamp...) — tu cai dinh dang
// rieng — de khi doi chieu ket qua logstat voi file meta, hai ben la hai cai dat doc lap.
#pragma once

#include <array>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace loggen {

inline const char* const kVersion = "0.1.0";

enum class Order { Sorted, Jitter, Shuffled };
enum class Dist { Uniform, Zipf };

struct GenParams {
    std::string   out;                       // --out (bat buoc voi CLI)
    std::string   meta;                      // --meta (mac dinh <out>.meta.json)
    std::uint64_t lines = 1000000;           // --lines: so dong VAT LY (ke ca loi va dong trong)
    double        size_mb = 0;               // --size-mb > 0: sinh den khi file >= size_mb MiB
    std::uint64_t seed = 42;
    std::int64_t  start_ms = 0;              // --start (mac dinh 2026-12-01T00:00:00.000)
    std::int64_t  duration_ms = 86400000;    // --duration 24h
    Order         order = Order::Jitter;
    std::int64_t  jitter_ms = 2000;
    std::uint32_t users = 1000, sessions = 10000, codes = 50;
    Dist          dist = Dist::Zipf;
    double        zipf_s = 1.1;
    std::array<std::uint32_t, 5> level_weights{5, 60, 15, 17, 3};   // DEBUG, INFO, WARN, ERROR, FATAL
    double        missing_user_rate = 0.02, missing_session_rate = 0.02;
    double        malformed_rate = 0.01;
    bool          long_lines = false;        // cho phep sinh E10 (dong > 4096 byte)
    double        blank_rate = 0.0;
    bool          crlf = false;              // --eol crlf
    std::uint32_t msg_min = 10, msg_max = 60;
};

// So dem thuc te cua file vua sinh — "dap an" ghi vao file meta (06 §4.2).
struct GenResult {
    std::uint64_t bytes = 0, physical_lines = 0, blank_lines = 0, total_lines = 0;
    std::uint64_t valid_events = 0, malformed_lines = 0;
    std::array<std::uint64_t, 12> malformed_by_reason{};   // chi so 1..11 = E01..E11
    // Tuy chon cho kiem thu: ma loi mong doi cua tung dong (0 = hop le, -1 = dong trong).
    std::vector<int> line_reasons;
};

// Sinh du lieu ra out. record_reasons = true -> dien GenResult::line_reasons (chi dung cho test).
GenResult generate(const GenParams& p, std::ostream& out, bool record_reasons = false);

// Noi dung file meta JSON (06 §4.2).
std::string meta_json(const GenParams& p, const GenResult& r, const std::string& command_line);

// Phan tich tham so dong lenh 06 §4.1. Loi -> tra false, err chua thong bao (khong dau).
bool parse_args(int argc, const char* const* argv, GenParams& p, std::string& err);

// Ham phu (cong khai de kiem thu).
std::string format_ts(std::int64_t ms);               // "YYYY-MM-DDTHH:MM:SS.mmm"
bool parse_ts(const std::string& s, std::int64_t& ms);
bool parse_duration(const std::string& s, std::int64_t& ms);
std::string user_id(std::uint64_t index1);            // 1 -> "u000001"
std::string session_id(std::uint64_t index1);         // 1 -> "s00000001" (hex chu thuong)
std::string code_name(std::uint64_t index0, std::uint32_t codes);   // 0 -> "OK", 1 -> "E001"...

}  // namespace loggen
