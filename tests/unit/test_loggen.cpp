// Kiem thu bo sinh log (tai lieu 16 §7: G-01, G-02, G-03; 15 TC-G1…G3; 14 §5).
// Sinh vao bo nho (ostringstream) roi cho logstat (ban tuan tu) dem lai va doi chieu voi
// "dap an" ma bo sinh tu ghi nhan (GenResult) — hai cai dat doc lap phai khop nhau.
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "buffer.hpp"
#include "engine.hpp"
#include "loggen_core.hpp"
#include "parser.hpp"
#include "stats.hpp"
#include "test_harness.hpp"
#include "topk.hpp"
#include "windows.hpp"

using namespace logstat;

namespace {

loggen::GenParams small(std::uint64_t lines) {
    loggen::GenParams p;
    loggen::parse_ts("2026-12-01T00:00:00.000", p.start_ms);
    p.out = "x.log";
    p.lines = lines;
    return p;
}

std::string gen(const loggen::GenParams& p, loggen::GenResult* r = nullptr, bool reasons = false) {
    std::ostringstream os;
    loggen::GenResult res = loggen::generate(p, os, reasons);
    if (r) *r = res;
    return os.str();
}

Buffer to_buffer(const std::string& s) { return Buffer(std::vector<char>(s.begin(), s.end())); }

// G-02: logstat dem lai phai bang dung so dem bo sinh ghi nhan.
int compare_counts(const loggen::GenParams& p) {
    loggen::GenResult r;
    const std::string text = gen(p, &r);
    const Buffer b = to_buffer(text);
    const Stats st = run_seq(b, 60000, 10);
    int bad = 0;
    auto eq = [&bad](std::uint64_t a, std::uint64_t e, const char* what) {
        if (a != e) {
            std::printf("    %s: logstat %llu, loggen %llu\n", what, static_cast<unsigned long long>(a),
                        static_cast<unsigned long long>(e));
            ++bad;
        }
    };
    eq(text.size(), r.bytes, "bytes");
    eq(st.physical_lines, r.physical_lines, "physical_lines");
    eq(st.blank_lines, r.blank_lines, "blank_lines");
    eq(st.total_lines, r.total_lines, "total_lines");
    eq(st.valid_events, r.valid_events, "valid_events");
    eq(st.malformed_lines, r.malformed_lines, "malformed_lines");
    for (std::size_t i = 1; i <= 11; ++i) eq(st.malformed_by_reason[i], r.malformed_by_reason[i], "malformed_by_reason");
    bad += static_cast<int>(check_invariants(st).size());
    if (st.valid_events > 0) {                                 // moi thoi diem trong [start, start + D)
        if (st.min_ts < p.start_ms || st.max_ts >= p.start_ms + p.duration_ms) ++bad;
    }
    return bad;
}

}  // namespace

// ---------------- ham phu ----------------

TEST(gen_ten_khoa) {
    CHECK_EQ(loggen::user_id(1), std::string("u000001"));
    CHECK_EQ(loggen::user_id(1000), std::string("u001000"));
    CHECK_EQ(loggen::session_id(1), std::string("s00000001"));
    CHECK_EQ(loggen::session_id(42), std::string("s0000002a"));
    CHECK_EQ(loggen::code_name(0, 50), std::string("OK"));
    CHECK_EQ(loggen::code_name(1, 50), std::string("E001"));
    CHECK_EQ(loggen::code_name(49, 50), std::string("E049"));
    CHECK_EQ(loggen::code_name(1, 5000), std::string("E0001"));
}

TEST(gen_thoi_gian_doc_lap_khop_logstat) {
    // Bo sinh co cach doi thoi gian rieng; doi chieu voi logstat (C3, C5) tren nhieu moc.
    for (std::int64_t ms = 0; ms < 253402300800000LL; ms += 86400000LL * 997 + 12345) {
        const std::string s = loggen::format_ts(ms);
        if (s != format_timestamp(ms)) {
            testh::report_failure(__FILE__, __LINE__, "format_ts khac: " + s);
            break;
        }
        std::int64_t a = -1, b = -2;
        loggen::parse_ts(s, a);
        parse_timestamp(s, b);
        if (a != ms || b != ms) {
            testh::report_failure(__FILE__, __LINE__, "parse_ts khac tai " + s);
            break;
        }
    }
}

// ---------------- G-01: tai lap ----------------

TEST(g01_cung_seed_giong_het) {
    loggen::GenParams p = small(3000);
    p.malformed_rate = 0.05;
    p.blank_rate = 0.05;
    const std::string a = gen(p), b = gen(p);
    CHECK(a == b);
    p.seed = 43;
    CHECK(gen(p) != a);                                      // doi seed -> doi du lieu
}

// ---------------- G-02: dem cua logstat = dap an cua bo sinh ----------------

TEST(g02_mac_dinh_zipf_jitter) {
    loggen::GenParams p = small(20000);
    p.malformed_rate = 0.05;
    p.blank_rate = 0.02;
    CHECK_EQ(compare_counts(p), 0);
}

TEST(g02_uniform_sorted_crlf) {
    loggen::GenParams p = small(20000);
    p.dist = loggen::Dist::Uniform;
    p.order = loggen::Order::Sorted;
    p.crlf = true;
    p.malformed_rate = 0.1;
    CHECK_EQ(compare_counts(p), 0);
}

TEST(g02_shuffled_long_lines) {
    loggen::GenParams p = small(5000);
    p.order = loggen::Order::Shuffled;
    p.long_lines = true;
    p.malformed_rate = 0.2;
    p.blank_rate = 0.1;
    CHECK_EQ(compare_counts(p), 0);
}

TEST(g02_size_mb) {
    loggen::GenParams p = small(0);
    p.size_mb = 0.25;
    loggen::GenResult r;
    const std::string text = gen(p, &r);
    CHECK(text.size() >= 262144);
    CHECK(text.size() < 262144 + 4300);                      // dung lai o het dong ngay khi du kich thuoc
    CHECK_EQ(compare_counts(p), 0);
}

TEST(g02_khong_dong_va_mot_dong) {
    CHECK_EQ(compare_counts(small(0)), 0);
    CHECK_EQ(compare_counts(small(1)), 0);
}

// ---------------- G-03: dong loi dung loai da ghi ----------------

TEST(g03_moi_dong_loi_dung_ma) {
    loggen::GenParams p = small(3000);
    p.malformed_rate = 1.0;
    p.long_lines = true;
    p.blank_rate = 0.05;
    loggen::GenResult r;
    const std::string text = gen(p, &r, true);
    std::size_t pos = 0, i = 0, wrong = 0;
    std::vector<int> seen(12, 0);
    while (pos < text.size()) {
        const std::string_view line = next_line(text, pos);
        if (i >= r.line_reasons.size()) { ++wrong; break; }   // so dong khac so ma da ghi
        const int want = r.line_reasons[i++];
        int got;
        if (is_blank(line)) {
            got = -1;
        } else {
            Event ev;
            got = static_cast<int>(parse_line(line, ev));
        }
        if (got != want) ++wrong;
        if (want > 0) seen[static_cast<std::size_t>(want)] = 1;
    }
    CHECK_EQ(i, r.line_reasons.size());
    CHECK_EQ(wrong, std::size_t{0});
    for (int k = 1; k <= 11; ++k) {
        if (!seen[static_cast<std::size_t>(k)]) testh::report_failure(__FILE__, __LINE__, "khong sinh ma loi E" + std::to_string(k));
    }
}

// ---------------- tinh chat du lieu ----------------

TEST(gen_sorted_khong_giam) {
    loggen::GenParams p = small(5000);
    p.order = loggen::Order::Sorted;
    p.malformed_rate = 0;
    const std::string text = gen(p);
    std::size_t pos = 0;
    std::int64_t prev = -1;
    int dec = 0;
    while (pos < text.size()) {
        Event ev;
        if (parse_line(next_line(text, pos), ev) == Reason::Ok) {
            if (ev.ts_ms < prev) ++dec;
            prev = ev.ts_ms;
        }
    }
    CHECK_EQ(dec, 0);
}

TEST(gen_zipf_hang_1_nhieu_nhat_uniform_deu) {
    loggen::GenParams p = small(20000);
    p.malformed_rate = 0;
    const Buffer z = to_buffer(gen(p));
    const Stats sz = run_seq(z, 60000, 0);
    const TopKResult tc = topk(sz.count_by_code, 1), tu = topk(sz.count_by_user, 1);
    CHECK(!tc.empty() && tc[0].key == "OK");                 // Zipf: hang 1 = OK (kiem tra rong truoc khi doc [0])
    CHECK(!tu.empty() && tu[0].key == "u000001");
    p.dist = loggen::Dist::Uniform;
    const Buffer u = to_buffer(gen(p));
    const Stats su = run_seq(u, 60000, 0);
    const double mean = static_cast<double>(su.valid_events) / 50.0;
    for (const auto& kv : su.count_by_code) {                // deu: khong ma nao lech qua 40% trung binh
        if (kv.second > mean * 1.4 || kv.second < mean * 0.6) {
            testh::report_failure(__FILE__, __LINE__, "uniform lech: " + std::string(kv.first));
        }
    }
    CHECK_EQ(su.count_by_code.size(), std::size_t{50});
}

TEST(gen_thieu_user_hai_dang) {
    loggen::GenParams p = small(20000);
    p.missing_user_rate = 0.2;
    p.malformed_rate = 0;
    const std::string text = gen(p);
    CHECK(text.find(" user=- ") != std::string::npos);       // dang ghi "-"
    const Buffer b = to_buffer(text);
    const Stats st = run_seq(b, 60000, 0);
    std::size_t dash = 0, pos = 0;
    while ((pos = text.find(" user=- ", pos)) != std::string::npos) { ++dash; ++pos; }
    CHECK(st.events_without_user > dash);                    // con lai la dang vang han truong
}

// ---------------- tham so dong lenh ----------------

TEST(gen_tham_so) {
    loggen::GenParams p;
    std::string err;
    const char* ok[] = {"loggen", "--out", "a.log", "--lines=100", "--dist", "uniform", "--eol", "crlf",
                        "--duration", "2h", "--level-weights", "INFO:1,ERROR:1"};
    CHECK(loggen::parse_args(12, ok, p, err));
    CHECK_EQ(p.lines, std::uint64_t{100});
    CHECK(p.dist == loggen::Dist::Uniform && p.crlf);
    CHECK_EQ(p.duration_ms, std::int64_t{7200000});
    CHECK_EQ(p.meta, std::string("a.log.meta.json"));
    CHECK_EQ(p.level_weights[0] + p.level_weights[2] + p.level_weights[4], 0u);
    const char* no_out[] = {"loggen", "--lines", "10"};
    loggen::GenParams fresh;                                   // tham so moi (p da co --out tu ca tren)
    CHECK(!loggen::parse_args(3, no_out, fresh, err) && err.find("--out") != std::string::npos);
    loggen::GenParams q;
    const char* both[] = {"loggen", "--out", "a", "--lines", "1", "--size-mb", "1"};
    CHECK(!loggen::parse_args(7, both, q, err));
    loggen::GenParams r;
    const char* bad[] = {"loggen", "--out", "a", "--dist", "normal"};
    CHECK(!loggen::parse_args(5, bad, r, err));
}
