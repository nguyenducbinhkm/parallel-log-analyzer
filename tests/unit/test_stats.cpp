// Kiem thu don vi cho loi thong ke (tai lieu 16 §3: U-S1, U-S2; 15 TC-F4).
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "buffer.hpp"
#include "parser.hpp"
#include "stats.hpp"
#include "test_harness.hpp"

using namespace logstat;

namespace {

constexpr std::int64_t kMinute = 60000;
const std::string kSample = std::string(LOGSTAT_TEST_DATA_DIR) + "/sample.log";

std::int64_t ts(std::string_view t) {
    std::int64_t v = 0;
    parse_timestamp(t, v);
    return v;
}

Event make_event(std::string_view t, Level lv, std::string_view code,
                 std::string_view user, std::string_view session) {
    Event e;
    e.ts_ms = ts(t);
    e.level = lv;
    e.code = code;
    e.user = user;
    e.session = session;
    return e;
}

// Vi tri dau moi dong trong [base, size) — chi de chon diem chia chunk trong test.
std::vector<std::size_t> line_starts(std::string_view buf, std::size_t base) {
    std::vector<std::size_t> v;
    std::size_t p = base;
    while (p < buf.size()) {
        v.push_back(p);
        const auto nl = buf.find('\n', p);
        if (nl == std::string_view::npos) break;
        p = nl + 1;
    }
    v.push_back(buf.size());
    return v;
}

Stats run_whole(const Buffer& b, std::size_t max_warn = 10) {
    Stats st(max_warn);
    process_buffer(b.view(), b.base(), b.size(), kMinute, st);
    return st;
}

std::uint64_t window_total(const Stats& st, std::int64_t w) {
    const auto it = st.count_by_window_level.find(w);
    if (it == st.count_by_window_level.end()) return 0;
    std::uint64_t s = 0;
    for (auto c : it->second) s += c;
    return s;
}

}  // namespace

// ---------------- floor_div, add_warning ----------------

TEST(us_floor_div) {
    CHECK_EQ(floor_div(0, 60000), std::int64_t{0});
    CHECK_EQ(floor_div(59999, 60000), std::int64_t{0});
    CHECK_EQ(floor_div(60000, 60000), std::int64_t{1});     // dung bien -> cua so sau
    CHECK_EQ(floor_div(-1, 60000), std::int64_t{-1});       // lam tron ve -vo cung, khong ve 0
    CHECK_EQ(floor_div(-60000, 60000), std::int64_t{-1});
    CHECK_EQ(floor_div(-60001, 60000), std::int64_t{-2});
}

TEST(us_add_warning_giu_offset_nho_nhat) {
    Stats st(3);
    for (std::uint64_t off : {50u, 10u, 40u, 30u, 20u, 60u}) add_warning(st, off, Reason::BadLevel);
    CHECK_EQ(st.warnings.size(), std::size_t{3});
    if (st.warnings.size() == 3) {
        CHECK_EQ(st.warnings[0].offset, std::uint64_t{10});
        CHECK_EQ(st.warnings[1].offset, std::uint64_t{20});
        CHECK_EQ(st.warnings[2].offset, std::uint64_t{30});
    }
    Stats none(0);
    add_warning(none, 5, Reason::BadLevel);
    CHECK(none.warnings.empty());
}

// ---------------- U-S1: update_counts ----------------

TEST(us1_update_counts_mot_su_kien) {
    Stats st;
    update_counts(st, make_event("2026-12-01T10:01:00.000", Level::Error, "E500", "alice", "s01"), kMinute);
    CHECK_EQ(st.valid_events, std::uint64_t{1});
    CHECK_EQ(st.count_by_level[static_cast<std::size_t>(Level::Error)], std::uint64_t{1});
    CHECK_EQ(st.count_by_code.at("E500"), std::uint64_t{1});
    CHECK_EQ(st.count_by_user.at("alice"), std::uint64_t{1});
    CHECK_EQ(st.count_by_session.at("s01"), std::uint64_t{1});
    CHECK_EQ(st.events_without_user, std::uint64_t{0});
    const std::int64_t w = ts("2026-12-01T10:01:00.000") / kMinute;
    CHECK_EQ(st.count_by_window_code.at(WinKey{w, "E500"}), std::uint64_t{1});
    CHECK_EQ(window_total(st, w), std::uint64_t{1});
    CHECK_EQ(st.min_ts, st.max_ts);
}

TEST(us1_update_counts_khong_user_session) {
    Stats st;
    update_counts(st, make_event("2026-12-01T10:03:05.000", Level::Info, "OK", "", ""), kMinute);
    CHECK_EQ(st.events_without_user, std::uint64_t{1});
    CHECK_EQ(st.events_without_session, std::uint64_t{1});
    CHECK(st.count_by_user.empty());
    CHECK(st.count_by_session.empty());
    // update_counts khong dem dong (viec cua process_buffer) -> gia lap 1 dong hop le
    // truoc khi kiem tra bat bien.
    st.physical_lines = st.total_lines = 1;
    CHECK(check_invariants(st).empty());
}

TEST(us1_bien_cua_so) {
    Stats st;
    update_counts(st, make_event("2026-12-01T10:00:59.999", Level::Warn, "W301", "", ""), kMinute);
    update_counts(st, make_event("2026-12-01T10:01:00.000", Level::Error, "E500", "", ""), kMinute);
    const std::int64_t w10 = ts("2026-12-01T10:00:00.000") / kMinute;
    CHECK_EQ(window_total(st, w10), std::uint64_t{1});
    CHECK_EQ(window_total(st, w10 + 1), std::uint64_t{1});
}

// ---------------- process_buffer tren tests/data/sample.log (06 §8.3, §8.5) ----------------

TEST(us_process_buffer_sample) {
    const Buffer b = read_file(kSample);
    const Stats st = run_whole(b);

    CHECK_EQ(st.physical_lines, std::uint64_t{20});
    CHECK_EQ(st.blank_lines, std::uint64_t{1});
    CHECK_EQ(st.total_lines, std::uint64_t{19});
    CHECK_EQ(st.valid_events, std::uint64_t{14});
    CHECK_EQ(st.malformed_lines, std::uint64_t{5});
    for (Reason r : {Reason::BadTsFormat, Reason::BadTsValue, Reason::BadLevel,
                     Reason::MissingCode, Reason::LeadingWhitespace}) {
        CHECK_EQ(st.malformed_by_reason[static_cast<std::size_t>(r)], std::uint64_t{1});
    }

    const CountMap code{{"D100", 1}, {"E404", 2}, {"E500", 3}, {"E900", 1}, {"OK", 5}, {"W301", 2}};
    const CountMap user{{"alice", 4}, {"bob", 3}, {"carol", 3}, {"dave", 2}};
    const CountMap session{{"s01", 2}, {"s02", 3}, {"s03", 3}, {"s04", 2}, {"s05", 1}};
    CHECK(st.count_by_code == code);
    CHECK(st.count_by_user == user);
    CHECK(st.count_by_session == session);
    // DEBUG 1, INFO 5, WARN 2, ERROR 5, FATAL 1 (thu tu enum)
    const std::array<std::uint64_t, kLevelCount> lv{1, 5, 2, 5, 1};
    CHECK(st.count_by_level == lv);
    CHECK_EQ(st.events_without_user, std::uint64_t{2});
    CHECK_EQ(st.events_without_session, std::uint64_t{3});
    CHECK_EQ(st.min_ts, ts("2026-12-01T10:00:05.120"));
    CHECK_EQ(st.max_ts, ts("2026-12-01T10:05:10.000"));

    // windows_total: 10:00 -> 4, 10:01 -> 4, 10:02 -> 3, 10:03 -> 2, 10:04 -> (khong co), 10:05 -> 1
    const std::int64_t w0 = ts("2026-12-01T10:00:00.000") / kMinute;
    CHECK_EQ(window_total(st, w0), std::uint64_t{4});
    CHECK_EQ(window_total(st, w0 + 1), std::uint64_t{4});
    CHECK_EQ(window_total(st, w0 + 2), std::uint64_t{3});
    CHECK_EQ(window_total(st, w0 + 3), std::uint64_t{2});
    CHECK(st.count_by_window_level.count(w0 + 4) == 0);
    CHECK_EQ(window_total(st, w0 + 5), std::uint64_t{1});
    CHECK_EQ(st.count_by_window_code.size(), std::size_t{13});   // 13 dong cua windows.csv
    CHECK_EQ(st.count_by_window_code.at(WinKey{w0, "E500"}), std::uint64_t{2});  // dong 2 va 15

    const std::vector<Warning> warn{{535, Reason::BadTsFormat}, {842, Reason::LeadingWhitespace},
                                    {882, Reason::BadLevel}, {1162, Reason::MissingCode},
                                    {1192, Reason::BadTsValue}};
    CHECK(st.warnings == warn);
    const auto errs = check_invariants(st);
    CHECK(errs.empty());
    for (const auto& e : errs) std::printf("    %s\n", e.c_str());
}

// ---------------- U-S2: merge_stats ----------------

TEST(us2_chia_2_chunk_moi_diem_roi_gop_bang_ca_file) {
    // Mo phong ban song song: chia tai MOI dau dong, xu ly rieng, gop lai -> phai bang ca file.
    const Buffer b = read_file(kSample);
    const Stats whole = run_whole(b);
    const auto starts = line_starts(b.view(), b.base());
    int bad = 0;
    for (std::size_t cut : starts) {
        Stats a, c;
        process_buffer(b.view(), b.base(), cut, kMinute, a);
        process_buffer(b.view(), cut, b.size(), kMinute, c);
        Stats ac = a;
        merge_stats(ac, c);
        Stats ca = c;                     // thu tu gop nguoc lai
        merge_stats(ca, a);
        if (ac != whole || ca != whole) ++bad;
    }
    CHECK_EQ(bad, 0);
    CHECK_EQ(starts.size(), std::size_t{21});   // 20 dau dong + cuoi file
}

TEST(us2_ket_hop_3_chunk_va_gop_rong) {
    const Buffer b = read_file(kSample);
    const Stats whole = run_whole(b, 2);           // chi giu 2 canh bao
    const auto s = line_starts(b.view(), b.base());
    Stats x(2), y(2), z(2);
    process_buffer(b.view(), s[0], s[7], kMinute, x);
    process_buffer(b.view(), s[7], s[14], kMinute, y);
    process_buffer(b.view(), s[14], s.back(), kMinute, z);
    Stats left = x;  merge_stats(left, y);  merge_stats(left, z);    // (x+y)+z
    Stats yz = y;    merge_stats(yz, z);
    Stats right = x; merge_stats(right, yz);                          // x+(y+z)
    Stats rev = z;   merge_stats(rev, y);   merge_stats(rev, x);      // thu tu bat ky
    CHECK(left == whole);
    CHECK(right == whole);
    CHECK(rev == whole);
    CHECK_EQ(whole.warnings.size(), std::size_t{2});
    Stats withEmpty = whole;
    merge_stats(withEmpty, Stats(2));                                  // gop voi Stats rong
    CHECK(withEmpty == whole);
}

TEST(us2_chunk_rong_va_dong_vat_qua_bien) {
    const Buffer b = read_file(kSample);
    const Stats whole = run_whole(b);
    // Chunk rong [p, p) khong dem gi.
    Stats e;
    process_buffer(b.view(), 100, 100, kMinute, e);
    CHECK_EQ(e.physical_lines, std::uint64_t{0});
    // Bien "end" roi GIUA dong: dong bat dau truoc end duoc xu ly tron ven.
    Stats first;
    process_buffer(b.view(), b.base(), 1, kMinute, first);   // end = 1, giua dong 1
    CHECK_EQ(first.physical_lines, std::uint64_t{1});
    CHECK_EQ(first.valid_events, std::uint64_t{1});
}

// ---------------- check_invariants phat hien sai ----------------

TEST(us_check_invariants_bat_duoc_sai) {
    const Buffer b = read_file(kSample);
    Stats st = run_whole(b);
    CHECK(check_invariants(st).empty());
    st.total_lines += 1;                         // lam hong co chu dich
    const auto errs = check_invariants(st);
    CHECK(errs.size() >= 2);                     // I1 va I2 deu sai
    Stats st2 = run_whole(b);
    st2.count_by_code["E500"] += 1;
    CHECK(!check_invariants(st2).empty());       // I5 sai
}
