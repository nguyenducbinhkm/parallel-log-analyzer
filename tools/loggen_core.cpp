// loggen_core.cpp — bo sinh log tong hop co seed (tai lieu 06 §4.1–4.3, 14 §1, §4).
//
// Tinh tai lap (06 §4.3): cung tham so + seed + phien ban -> file giong het tung byte.
//  - Bo sinh so ngau nhien: std::mt19937_64 (chuan C++ quy dinh chinh xac day so).
//  - KHONG dung std::uniform_*_distribution (chuan khong quy dinh thuat toan -> khac trinh bien dich
//    co the ra so khac). Tu cai: so thuc [0,1) = (x >> 11) * 2^-53; so nguyen [0,n) bang loai bo.
//  - Zipf: bang ham phan phoi tich luy (CDF) tinh san + tim kiem nhi phan.
//  - Chay don luong, thu tu goi bo sinh so co dinh.
#include "loggen_core.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>
#include <sstream>

namespace loggen {

namespace {

const char* const kLevels[5] = {"DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
const char* const kMixedCase[5] = {"Debug", "Info", "Warn", "Error", "Fatal"};   // cho dong E04
const char kMsgChars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789     ";

class Rng {
public:
    explicit Rng(std::uint64_t seed) : eng_(seed) {}
    std::uint64_t next() { return eng_(); }
    double unit() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }  // [0,1)
    std::uint64_t below(std::uint64_t n) {                      // so nguyen deu trong [0, n), n >= 1
        const std::uint64_t limit = std::numeric_limits<std::uint64_t>::max() -
                                    std::numeric_limits<std::uint64_t>::max() % n;
        std::uint64_t x;
        do { x = next(); } while (x >= limit);                  // loai bo de khong lech phan phoi
        return x % n;
    }
    std::int64_t between(std::int64_t lo, std::int64_t hi) {   // [lo, hi]
        return lo + static_cast<std::int64_t>(below(static_cast<std::uint64_t>(hi - lo) + 1));
    }
private:
    std::mt19937_64 eng_;
};

// Chon phan tu theo phan phoi deu hoac Zipf (hang 1 = chi so 0 co xac suat lon nhat).
class Picker {
public:
    Picker(std::uint64_t n, Dist d, double s) : n_(n), dist_(d) {
        if (d == Dist::Zipf) {
            cdf_.resize(n);
            double acc = 0;
            for (std::uint64_t r = 1; r <= n; ++r) {
                acc += 1.0 / std::pow(static_cast<double>(r), s);
                cdf_[r - 1] = acc;
            }
            for (double& c : cdf_) c /= acc;
        }
    }
    std::uint64_t pick(Rng& rng) const {                        // chi so 0..n-1
        if (dist_ == Dist::Uniform) return rng.below(n_);
        const double u = rng.unit();
        const auto it = std::upper_bound(cdf_.begin(), cdf_.end(), u);
        return std::min<std::uint64_t>(static_cast<std::uint64_t>(it - cdf_.begin()), n_ - 1);
    }
private:
    std::uint64_t n_;
    Dist dist_;
    std::vector<double> cdf_;
};

bool is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }
int month_len(int y, int m) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && is_leap(y)) ? 29 : d[m - 1];
}

// Ngay -> "YYYY-MM-DD" bang cach dem tung nam/thang (doc lap voi cong thuc cua logstat).
std::string date_of_day(std::int64_t day) {
    int y = 1970;
    while (true) {
        const int len = is_leap(y) ? 366 : 365;
        if (day < len) break;
        day -= len;
        ++y;
    }
    int m = 1;
    while (day >= month_len(y, m)) {
        day -= month_len(y, m);
        ++m;
    }
    char b[32];
    std::snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, static_cast<int>(day) + 1);
    return b;
}

// Cach dinh dang co bo nho dem theo ngay (du lieu cung ngay -> khong tinh lai lich).
class TsFormatter {
public:
    std::string operator()(std::int64_t ms) {
        const std::int64_t day = ms / 86400000;
        if (day != cached_day_) {
            cached_day_ = day;
            cached_ = date_of_day(day);
        }
        const std::int64_t r = ms % 86400000;
        char b[48];
        std::snprintf(b, sizeof b, "%sT%02d:%02d:%02d.%03d", cached_.c_str(),
                      static_cast<int>(r / 3600000), static_cast<int>(r / 60000 % 60),
                      static_cast<int>(r / 1000 % 60), static_cast<int>(r % 1000));
        return b;
    }
private:
    std::int64_t cached_day_ = -1;
    std::string cached_;
};

std::string fmt_double(double v) {
    std::ostringstream os;
    os.precision(17);
    os << v;
    return os.str();
}

std::string jstr(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}

}  // namespace

std::string format_ts(std::int64_t ms) { return TsFormatter{}(ms); }

bool parse_ts(const std::string& s, std::int64_t& ms) {
    int y, mo, d, h, mi, sec, msec = 0;
    if (s.size() != 19 && s.size() != 23) return false;
    if (std::sscanf(s.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &sec) != 6) return false;
    if (s.size() == 23 && std::sscanf(s.c_str() + 19, ".%3d", &msec) != 1) return false;
    if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > month_len(y, mo) || h > 23 || mi > 59 || sec > 59) {
        return false;
    }
    std::int64_t days = 0;
    for (int yy = 1970; yy < y; ++yy) days += is_leap(yy) ? 366 : 365;
    for (int mm = 1; mm < mo; ++mm) days += month_len(y, mm);
    days += d - 1;
    ms = (((days * 24 + h) * 60 + mi) * 60 + sec) * 1000 + msec;
    return true;
}

bool parse_duration(const std::string& s, std::int64_t& ms) {
    std::size_t i = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
    if (i == 0 || i > 15) return false;
    const std::int64_t n = std::stoll(s.substr(0, i));
    const std::string u = s.substr(i);
    std::int64_t mult;
    if (u == "ms") mult = 1;
    else if (u == "s") mult = 1000;
    else if (u == "m") mult = 60000;
    else if (u == "h") mult = 3600000;
    else if (u == "d") mult = 86400000;
    else return false;
    ms = n * mult;
    return ms > 0;
}

std::string user_id(std::uint64_t i) {
    char b[32];
    std::snprintf(b, sizeof b, "u%06llu", static_cast<unsigned long long>(i));
    return b;
}

std::string session_id(std::uint64_t i) {
    char b[32];
    std::snprintf(b, sizeof b, "s%08llx", static_cast<unsigned long long>(i));
    return b;
}

std::string code_name(std::uint64_t i, std::uint32_t codes) {
    if (i == 0) return "OK";
    int width = 3;                                   // E001…; rong hon neu codes - 1 >= 1000
    for (std::uint64_t m = codes - 1; m >= 1000; m /= 10) ++width;
    char b[32];
    std::snprintf(b, sizeof b, "E%0*llu", width, static_cast<unsigned long long>(i));
    return b;
}

GenResult generate(const GenParams& p, std::ostream& out, bool record_reasons) {
    GenResult res;
    Rng rng(p.seed);
    const Picker pick_user(p.users, p.dist, p.zipf_s);
    const Picker pick_session(p.sessions, p.dist, p.zipf_s);
    const Picker pick_code(p.codes, p.dist, p.zipf_s);
    std::uint32_t wsum = 0;
    for (auto w : p.level_weights) wsum += w;

    // Danh sach loai loi duoc sinh (06 §4.1): E01..E09, E11; E10 chi khi --long-lines.
    std::vector<int> kinds = {1, 2, 3, 4, 5, 6, 7, 8, 9, 11};
    if (p.long_lines) kinds.push_back(10);

    const char* eol = p.crlf ? "\r\n" : "\n";
    const std::uint64_t target_bytes =
        p.size_mb > 0 ? static_cast<std::uint64_t>(p.size_mb * 1048576.0) : 0;
    // Che do --size-mb chua biet truoc so dong: uoc luong ~100 byte/dong de rai thoi gian.
    const std::uint64_t n_est = p.size_mb > 0 ? std::max<std::uint64_t>(1, target_bytes / 100) : p.lines;

    TsFormatter fmt;
    std::string buf;
    buf.reserve(1 << 21);
    auto flush = [&]() {
        out.write(buf.data(), static_cast<std::streamsize>(buf.size()));
        res.bytes += buf.size();
        buf.clear();
    };

    for (std::uint64_t i = 0;; ++i) {
        if (p.size_mb > 0) {
            if (res.bytes + buf.size() >= target_bytes) break;
        } else if (i >= p.lines) {
            break;
        }
        ++res.physical_lines;

        if (p.blank_rate > 0 && rng.unit() < p.blank_rate) {          // dong trong
            ++res.blank_lines;
            buf += eol;
            if (record_reasons) res.line_reasons.push_back(-1);
            if (buf.size() >= (1u << 20)) flush();
            continue;
        }
        ++res.total_lines;

        // --- thoi diem ---
        std::int64_t ts;
        const std::int64_t last = p.start_ms + p.duration_ms - 1;
        const std::uint64_t idx = std::min(i, n_est - 1);
        const std::int64_t base = p.start_ms + static_cast<std::int64_t>(
            static_cast<long double>(idx) * p.duration_ms / static_cast<long double>(n_est));
        if (p.order == Order::Sorted) {
            ts = base;
        } else if (p.order == Order::Jitter) {
            ts = std::clamp(base + rng.between(-p.jitter_ms, p.jitter_ms), p.start_ms, last);
        } else {
            ts = p.start_ms + static_cast<std::int64_t>(rng.below(static_cast<std::uint64_t>(p.duration_ms)));
        }

        // --- level, code, user, session, msg ---
        std::uint64_t lw = rng.below(wsum);
        int lv = 0;
        while (lw >= p.level_weights[static_cast<std::size_t>(lv)]) {
            lw -= p.level_weights[static_cast<std::size_t>(lv)];
            ++lv;
        }
        const std::string code = code_name(pick_code.pick(rng), p.codes);
        std::string user_part, session_part;
        if (rng.unit() < p.missing_user_rate) {
            if (rng.unit() < 0.5) user_part = " user=-";              // nua ghi "-", nua bo han truong
        } else {
            user_part = " user=" + user_id(pick_user.pick(rng) + 1);
        }
        if (rng.unit() < p.missing_session_rate) {
            if (rng.unit() < 0.5) session_part = " session=-";
        } else {
            session_part = " session=" + session_id(pick_session.pick(rng) + 1);
        }
        const std::int64_t mlen = rng.between(p.msg_min, p.msg_max);
        std::string msg;
        msg.reserve(static_cast<std::size_t>(mlen));
        for (std::int64_t c = 0; c < mlen; ++c) msg += kMsgChars[rng.below(sizeof(kMsgChars) - 1)];

        const std::string tss = fmt(ts);
        std::string line;
        int reason = 0;
        if (p.malformed_rate > 0 && rng.unit() < p.malformed_rate) {
            reason = kinds[rng.below(kinds.size())];
            switch (reason) {
                case 1: {                                              // E01: dau cach thay 'T'
                    std::string t = tss;
                    t[10] = ' ';
                    line = t + " " + kLevels[lv] + " " + code;
                    break;
                }
                case 2: {                                              // E02: thang 13 (dung mau)
                    std::string t = tss;
                    t[5] = '1';
                    t[6] = '3';
                    line = t + " " + kLevels[lv] + " " + code;
                    break;
                }
                case 3: line = tss; break;                             // E03: chi co timestamp
                case 4: line = tss + " " + kMixedCase[lv] + " " + code; break;          // E04
                case 5: line = tss + " " + kLevels[lv]; break;                          // E05
                case 6: line = tss + " " + kLevels[lv] + " bad-code"; break;            // E06
                case 7: line = tss + " " + kLevels[lv] + " " + code + " user= session=s1"; break;  // E07
                case 8: line = tss + " " + kLevels[lv] + " " + code + " user=u000001 session=s#1"; break;  // E08
                case 9: line = tss + " " + kLevels[lv] + " " + code + " ip=10.0.0.1"; break;  // E09
                case 10:                                               // E10: dong > 4096 byte
                    line = tss + " " + kLevels[lv] + " " + code + " msg=\"" + std::string(4100, 'x') + "\"";
                    break;
                default:                                               // E11: dong tiep noi stack trace
                    line = "    at com.example.App.run(App.java:" + std::to_string(i % 1000) + ")";
                    reason = 11;
            }
            ++res.malformed_lines;
            ++res.malformed_by_reason[static_cast<std::size_t>(reason)];
        } else {
            line = tss + " " + kLevels[lv] + " " + code + user_part + session_part + " msg=\"" + msg + "\"";
            ++res.valid_events;
        }
        if (record_reasons) res.line_reasons.push_back(reason);
        buf += line;
        buf += eol;
        if (buf.size() >= (1u << 20)) flush();
    }
    flush();
    return res;
}

std::string meta_json(const GenParams& p, const GenResult& r, const std::string& cmd) {
    static const char* const order_names[] = {"sorted", "jitter", "shuffled"};
    std::string j = "{\n";
    j += "  \"generator\": \"loggen\",\n";
    j += std::string("  \"generator_version\": \"") + kVersion + "\",\n";
    j += "  \"synthetic\": true,\n";
    j += "  \"command_line\": " + jstr(cmd) + ",\n";
    j += "  \"params\": {\"lines\": " + std::to_string(p.lines) + ", \"size_mb\": " + fmt_double(p.size_mb) +
         ", \"seed\": " + std::to_string(p.seed) + ", \"start\": " + jstr(format_ts(p.start_ms)) +
         ", \"duration_ms\": " + std::to_string(p.duration_ms) +
         ", \"order\": \"" + order_names[static_cast<int>(p.order)] + "\", \"jitter_ms\": " + std::to_string(p.jitter_ms) +
         ", \"users\": " + std::to_string(p.users) + ", \"sessions\": " + std::to_string(p.sessions) +
         ", \"codes\": " + std::to_string(p.codes) + ", \"dist\": \"" + (p.dist == Dist::Zipf ? "zipf" : "uniform") +
         "\", \"zipf_s\": " + fmt_double(p.zipf_s) + ", \"level_weights\": {";
    for (int i = 0; i < 5; ++i) {
        j += std::string(i ? ", " : "") + "\"" + kLevels[i] + "\": " + std::to_string(p.level_weights[static_cast<std::size_t>(i)]);
    }
    j += "}, \"missing_user_rate\": " + fmt_double(p.missing_user_rate) +
         ", \"missing_session_rate\": " + fmt_double(p.missing_session_rate) +
         ", \"malformed_rate\": " + fmt_double(p.malformed_rate) + ", \"long_lines\": " + (p.long_lines ? "true" : "false") +
         ", \"blank_rate\": " + fmt_double(p.blank_rate) + ", \"eol\": \"" + (p.crlf ? "crlf" : "lf") +
         "\", \"msg_len\": [" + std::to_string(p.msg_min) + ", " + std::to_string(p.msg_max) + "]},\n";
    j += "  \"actual\": {\"bytes\": " + std::to_string(r.bytes) + ", \"physical_lines\": " + std::to_string(r.physical_lines) +
         ", \"blank_lines\": " + std::to_string(r.blank_lines) + ", \"total_lines\": " + std::to_string(r.total_lines) +
         ", \"valid_events\": " + std::to_string(r.valid_events) + ", \"malformed_lines\": " + std::to_string(r.malformed_lines) +
         ",\n             \"malformed_by_reason\": {";
    for (int i = 1; i <= 11; ++i) {
        char k[8];
        std::snprintf(k, sizeof k, "E%02d", i);
        j += std::string(i > 1 ? ", " : "") + "\"" + k + "\": " + std::to_string(r.malformed_by_reason[static_cast<std::size_t>(i)]);
    }
    j += "}}\n}\n";
    return j;
}

bool parse_args(int argc, const char* const* argv, GenParams& p, std::string& err) {
    parse_ts("2026-12-01T00:00:00.000", p.start_ms);
    bool have_lines = false, have_size = false;
    auto bad = [&err](const std::string& m) { err = m; return false; };
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i], v;
        const auto eq = a.find('=');
        if (a.rfind("--", 0) != 0) return bad("tham so khong ro: " + a);
        if (eq != std::string::npos) {
            v = a.substr(eq + 1);
            a = a.substr(0, eq);
        }
        const bool is_flag = (a == "--long-lines");
        if (!is_flag && eq == std::string::npos) {
            if (i + 1 >= argc) return bad("thieu gia tri cho " + a);
            v = argv[++i];
        }
        try {
            if (a == "--out") p.out = v;
            else if (a == "--meta") p.meta = v;
            else if (a == "--lines") { p.lines = std::stoull(v); have_lines = true; }
            else if (a == "--size-mb") { p.size_mb = std::stod(v); have_size = true; if (p.size_mb <= 0) return bad("--size-mb phai > 0"); }
            else if (a == "--seed") p.seed = std::stoull(v);
            else if (a == "--start") { if (!parse_ts(v, p.start_ms)) return bad("--start khong hop le: " + v); }
            else if (a == "--duration") { if (!parse_duration(v, p.duration_ms)) return bad("--duration khong hop le: " + v); }
            else if (a == "--order") {
                if (v == "sorted") p.order = Order::Sorted;
                else if (v == "jitter") p.order = Order::Jitter;
                else if (v == "shuffled") p.order = Order::Shuffled;
                else return bad("--order chi nhan sorted|jitter|shuffled");
            }
            else if (a == "--jitter-ms") { p.jitter_ms = std::stoll(v); if (p.jitter_ms < 0) return bad("--jitter-ms phai >= 0"); }
            else if (a == "--users") { p.users = static_cast<std::uint32_t>(std::stoul(v)); if (p.users < 1) return bad("--users phai >= 1"); }
            else if (a == "--sessions") { p.sessions = static_cast<std::uint32_t>(std::stoul(v)); if (p.sessions < 1) return bad("--sessions phai >= 1"); }
            else if (a == "--codes") { p.codes = static_cast<std::uint32_t>(std::stoul(v)); if (p.codes < 1) return bad("--codes phai >= 1"); }
            else if (a == "--dist") {
                if (v == "uniform") p.dist = Dist::Uniform;
                else if (v == "zipf") p.dist = Dist::Zipf;
                else return bad("--dist chi nhan uniform|zipf");
            }
            else if (a == "--zipf-s") { p.zipf_s = std::stod(v); if (!(p.zipf_s > 0)) return bad("--zipf-s phai > 0"); }
            else if (a == "--level-weights") {
                std::array<std::uint32_t, 5> w{};
                std::stringstream ss(v);
                std::string item;
                while (std::getline(ss, item, ',')) {
                    const auto c = item.find(':');
                    if (c == std::string::npos) return bad("--level-weights sai dang LEVEL:so");
                    int idx = -1;
                    for (int k = 0; k < 5; ++k) if (item.substr(0, c) == kLevels[k]) idx = k;
                    if (idx < 0) return bad("--level-weights: level khong ro: " + item.substr(0, c));
                    w[static_cast<std::size_t>(idx)] = static_cast<std::uint32_t>(std::stoul(item.substr(c + 1)));
                }
                std::uint32_t sum = 0;
                for (auto x : w) sum += x;
                if (sum == 0) return bad("--level-weights: tong trong so phai > 0");
                p.level_weights = w;
            }
            else if (a == "--missing-user-rate") p.missing_user_rate = std::stod(v);
            else if (a == "--missing-session-rate") p.missing_session_rate = std::stod(v);
            else if (a == "--malformed-rate") p.malformed_rate = std::stod(v);
            else if (a == "--blank-rate") p.blank_rate = std::stod(v);
            else if (a == "--long-lines") p.long_lines = true;
            else if (a == "--eol") {
                if (v == "lf") p.crlf = false;
                else if (v == "crlf") p.crlf = true;
                else return bad("--eol chi nhan lf|crlf");
            }
            else if (a == "--msg-len") {
                const auto c = v.find(':');
                if (c == std::string::npos) return bad("--msg-len sai dang MIN:MAX");
                p.msg_min = static_cast<std::uint32_t>(std::stoul(v.substr(0, c)));
                p.msg_max = static_cast<std::uint32_t>(std::stoul(v.substr(c + 1)));
                if (p.msg_min > p.msg_max || p.msg_max > 3000) return bad("--msg-len can MIN <= MAX <= 3000");
            }
            else return bad("tham so khong ro: " + a);
        } catch (const std::exception&) {
            return bad("gia tri khong hop le cho " + a + ": " + v);
        }
    }
    for (double r : {p.missing_user_rate, p.missing_session_rate, p.malformed_rate, p.blank_rate}) {
        if (!(r >= 0 && r <= 1)) return bad("cac ti le phai nam trong [0, 1]");
    }
    if (have_lines && have_size) return bad("khong dung dong thoi --lines va --size-mb");
    if (p.out.empty()) return bad("thieu tham so bat buoc --out");
    if (p.meta.empty()) p.meta = p.out + ".meta.json";
    return true;
}

}  // namespace loggen
