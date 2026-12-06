// output_csv.cpp — bang ket qua, noi dung CSV, ghi file va hash dau ra (tai lieu 06 §6.1–6.2, §7.1).
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "output.hpp"

namespace logstat {

namespace {

using KeyCount = std::pair<std::string_view, std::uint64_t>;

std::vector<KeyCount> sorted_by_key(const CountMap& m) {
    std::vector<KeyCount> v(m.begin(), m.end());
    std::sort(v.begin(), v.end(), [](const KeyCount& a, const KeyCount& b) { return a.first < b.first; });
    return v;
}

void append_count_line(std::string& s, std::string_view key, std::uint64_t count) {
    s.append(key.data(), key.size());
    s += ',';
    s += std::to_string(count);
    s += '\n';
}

}  // namespace

ResultTables build_result_tables(const Stats& st, std::size_t k, std::int64_t window_ms, WindowBy by) {
    ResultTables t;
    t.k = k;
    t.window_ms = window_ms;
    t.window_by = by;
    t.top_code = topk(st.count_by_code, k);
    t.top_user = topk(st.count_by_user, k);
    t.top_session = topk(st.count_by_session, k);
    t.windows = build_window_rows(st, window_ms, by);
    t.window_totals = build_window_totals(st, window_ms);
    return t;
}

std::string csv_counts(const char* key_header, const CountMap& counts) {
    std::string s = std::string(key_header) + ",count\n";
    for (const auto& kv : sorted_by_key(counts)) append_count_line(s, kv.first, kv.second);
    return s;
}

std::string csv_levels(const Stats& st) {
    // Thu tu byte cua ten level: DEBUG, ERROR, FATAL, INFO, WARN (06 §6.2). Bo level dem 0.
    static constexpr Level kByName[kLevelCount] = {Level::Debug, Level::Error, Level::Fatal,
                                                   Level::Info, Level::Warn};
    std::string s = "level,count\n";
    for (Level lv : kByName) {
        const std::uint64_t c = st.count_by_level[static_cast<std::size_t>(lv)];
        if (c > 0) append_count_line(s, level_name(lv), c);
    }
    return s;
}

std::string csv_topk(const TopKResult& r) {
    std::string s = "rank,key,count\n";
    for (std::size_t i = 0; i < r.size(); ++i) {
        s += std::to_string(i + 1);
        s += ',';
        append_count_line(s, r[i].key, r[i].count);
    }
    return s;
}

std::string csv_windows(const std::vector<WindowRow>& rows) {
    std::string s = "window_start,window_end,level_or_code,count\n";
    for (const auto& r : rows) {
        s += format_timestamp(r.start_ms);
        s += ',';
        s += format_timestamp(r.end_ms);
        s += ',';
        append_count_line(s, r.key, r.count);
    }
    return s;
}

std::string csv_window_totals(const std::vector<WindowTotalRow>& rows) {
    std::string s = "window_start,window_end,count\n";
    for (const auto& r : rows) {
        s += format_timestamp(r.start_ms);
        s += ',';
        s += format_timestamp(r.end_ms);
        s += ',';
        s += std::to_string(r.count);
        s += '\n';
    }
    return s;
}

CsvFiles build_csv_files(const Stats& st, const ResultTables& t) {
    CsvFiles f = {
        {"counts_by_code.csv", csv_counts("code", st.count_by_code)},
        {"counts_by_level.csv", csv_levels(st)},
        {"counts_by_session.csv", csv_counts("session", st.count_by_session)},
        {"counts_by_user.csv", csv_counts("user", st.count_by_user)},
        {"topk_code.csv", csv_topk(t.top_code)},
        {"topk_session.csv", csv_topk(t.top_session)},
        {"topk_user.csv", csv_topk(t.top_user)},
        {"windows.csv", csv_windows(t.windows)},
        {"windows_total.csv", csv_window_totals(t.window_totals)},
    };
    std::sort(f.begin(), f.end());              // dam bao thu tu ten file cho output_hash
    return f;
}

void write_text_file(const std::string& path, const std::string& content) {
    // Nhi phan: tren Windows khong tu doi '\n' thanh "\r\n" (06 §6.1).
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw OutputError("khong ghi duoc file: " + path);
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    out.close();
    if (!out) throw OutputError("khong ghi duoc file: " + path);
}

void write_csv_files(const std::string& out_dir, const CsvFiles& files) {
    std::error_code ec;
    std::filesystem::create_directories(out_dir, ec);
    if (ec || !std::filesystem::is_directory(out_dir)) {
        throw OutputError("khong tao duoc thu muc output: " + out_dir);
    }
    for (const auto& f : files) write_text_file(out_dir + "/" + f.first, f.second);
}

std::string output_hash(const CsvFiles& files) {
    // FNV-1a 64 bit: h = offset_basis; voi moi byte: h ^= byte; h *= prime.
    std::uint64_t h = 0xcbf29ce484222325ULL;
    for (const auto& f : files) {
        for (unsigned char c : f.second) {
            h ^= c;
            h *= 0x100000001b3ULL;
        }
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(h));
    return std::string(buf);
}

std::string format_duration(std::int64_t ms) {
    struct Unit { std::int64_t size; const char* name; };
    static constexpr Unit kUnits[] = {{86400000, "d"}, {3600000, "h"}, {60000, "m"}, {1000, "s"}};
    for (const Unit& u : kUnits) {
        if (ms > 0 && ms % u.size == 0) return std::to_string(ms / u.size) + u.name;
    }
    return std::to_string(ms) + "ms";
}

}  // namespace logstat
