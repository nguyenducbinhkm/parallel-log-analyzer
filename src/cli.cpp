#include <charconv>
#include <set>
#include <string_view>

#include "config.hpp"

namespace logstat {

namespace {

template <class T>
bool parse_number(std::string_view text, T& value) {
    T parsed{};
    const auto r = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (r.ec != std::errc{} || r.ptr != text.data() + text.size() || text.empty()) return false;
    value = parsed;
    return true;
}

std::string quoted(std::string_view v) { return "'" + std::string(v) + "'"; }

bool is_flag(std::string_view name) {
    return name == "--quiet" || name == "--help" || name == "-h" || name == "--version";
}

}  // namespace

bool parse_duration(const std::string& text, std::int64_t& ms) {
    std::size_t i = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') ++i;
    if (i == 0 || i > 12) return false;
    std::int64_t n = 0;
    if (!parse_number(std::string_view(text).substr(0, i), n) || n <= 0) return false;
    const std::string unit = text.substr(i);
    std::int64_t mult;
    if (unit == "ms") mult = 1;
    else if (unit == "s") mult = 1000;
    else if (unit == "m") mult = 60000;
    else if (unit == "h") mult = 3600000;
    else if (unit == "d") mult = 86400000;
    else return false;
    ms = n * mult;
    return true;
}

const char* usage_text() noexcept {
    return "cach dung: logstat --input <file> [--mode seq|par] [--threads N] [--chunks-per-thread C]\n"
           "                   [--chunk-bytes B] [--k K] [--window W] [--window-by code|level]\n"
           "                   [--out-dir DIR] [--format csv|json|all|none] [--max-warnings N] [--quiet]\n"
           "                   [--bench-append FILE] [--bench-rep R] [--bench-cache cold|warm|unknown]\n"
           "                   [--bench-tag TEXT] [--help] [--version]\n"
           "  W vi du: 500ms, 30s, 1m, 1h, 1d\n";
}

bool parse_args(int argc, const char* const* argv, Config& c, std::string& error) {
    std::set<std::string> seen;
    for (int i = 1; i < argc; ++i) {
        std::string name = argv[i];
        std::string value;
        bool has_value = false;
        const auto eq = name.find('=');
        if (name.rfind("--", 0) == 0 && eq != std::string::npos) {
            value = name.substr(eq + 1);
            name = name.substr(0, eq);
            has_value = true;
        }
        if (!seen.insert(name == "-h" ? "--help" : name).second) {
            error = "tuy chon bi lap: " + name;
            return false;
        }
        if (is_flag(name)) {
            if (has_value) {
                error = "tuy chon " + name + " khong nhan gia tri";
                return false;
            }
            if (name == "--quiet") c.quiet = true;
            else if (name == "--version") c.show_version = true;
            else c.show_help = true;
            continue;
        }
        static const std::set<std::string> kKnown = {
            "--input", "--mode", "--threads", "--chunks-per-thread", "--chunk-bytes", "--k", "--window",
            "--window-by", "--out-dir", "--format", "--max-warnings", "--bench-append", "--bench-rep",
            "--bench-cache", "--bench-tag"};
        if (kKnown.count(name) == 0) {
            error = "tuy chon khong ro: " + name;
            return false;
        }
        if (!has_value) {
            if (i + 1 >= argc) {
                error = "thieu gia tri cho " + name;
                return false;
            }
            value = argv[++i];
        }

        if (name == "--input") {
            c.input = value;
        } else if (name == "--out-dir") {
            c.out_dir = value;
        } else if (name == "--mode") {
            if (value == "seq") c.mode = Mode::Sequential;
            else if (value == "par") c.mode = Mode::Parallel;
            else { error = "--mode khong hop le: " + quoted(value) + " (chi nhan seq hoac par)"; return false; }
        } else if (name == "--threads") {
            if (!parse_number(value, c.threads) || c.threads < 1 || c.threads > 1024) {
                error = "--threads khong hop le: " + quoted(value) + " (can so nguyen 1..1024)";
                return false;
            }
            c.threads_given = true;
        } else if (name == "--chunks-per-thread") {
            if (!parse_number(value, c.chunks_per_thread) || c.chunks_per_thread < 1 || c.chunks_per_thread > 1024) {
                error = "--chunks-per-thread khong hop le: " + quoted(value) + " (can so nguyen 1..1024)";
                return false;
            }
        } else if (name == "--chunk-bytes") {
            if (!parse_number(value, c.chunk_bytes) || c.chunk_bytes < 1) {
                error = "--chunk-bytes khong hop le: " + quoted(value) + " (can so nguyen >= 1)";
                return false;
            }
        } else if (name == "--k") {
            if (!parse_number(value, c.k) || c.k < 1 || c.k > 1000000) {
                error = "--k khong hop le: " + quoted(value) + " (can so nguyen 1..1000000)";
                return false;
            }
        } else if (name == "--window") {
            if (!parse_duration(value, c.window_ms) || c.window_ms > 30LL * 86400000) {
                error = "--window khong hop le: " + quoted(value) + " (vi du hop le: 500ms, 30s, 1m, 1h)";
                return false;
            }
        } else if (name == "--window-by") {
            if (value == "code") c.window_by = WindowBy::Code;
            else if (value == "level") c.window_by = WindowBy::Level;
            else { error = "--window-by khong hop le: " + quoted(value) + " (chi nhan code hoac level)"; return false; }
        } else if (name == "--format") {
            if (value != "csv" && value != "json" && value != "all" && value != "none") {
                error = "--format khong hop le: " + quoted(value) + " (chi nhan csv, json, all, none)";
                return false;
            }
            c.format = value;
        } else if (name == "--max-warnings") {
            if (!parse_number(value, c.max_warnings)) {
                error = "--max-warnings khong hop le: " + quoted(value) + " (can so nguyen >= 0)";
                return false;
            }
        } else if (name == "--bench-append") {
            c.bench_append = value;
        } else if (name == "--bench-rep") {
            if (!parse_number(value, c.bench_rep) || c.bench_rep < 0) {
                error = "--bench-rep khong hop le: " + quoted(value);
                return false;
            }
        } else if (name == "--bench-cache") {
            if (value != "cold" && value != "warm" && value != "unknown") {
                error = "--bench-cache khong hop le: " + quoted(value) + " (chi nhan cold, warm, unknown)";
                return false;
            }
            c.bench_cache = value;
        } else if (name == "--bench-tag") {
            if (value.find_first_of(",\"\r\n") != std::string::npos) {
                error = "--bench-tag khong duoc chua dau phay, ngoac kep hay xuong dong";
                return false;
            }
            c.bench_tag = value;
        }
    }
    if (c.show_help || c.show_version) return true;
    if (c.input.empty()) {
        error = "thieu tham so bat buoc --input";
        return false;
    }
    return true;
}

}  // namespace logstat
