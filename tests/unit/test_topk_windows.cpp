// Kiem thu don vi cho top-k va cua so thoi gian (tai lieu 16 §3: U-T1, U-W1; 15 TC-F5, TC-F6).
// Ket qua tren sample.log duoc so TUNG BYTE voi dap an tests/expected/ (chuc nang C2).
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "buffer.hpp"
#include "parser.hpp"
#include "stats.hpp"
#include "test_harness.hpp"
#include "topk.hpp"
#include "windows.hpp"

using namespace logstat;

namespace {

constexpr std::int64_t kMinute = 60000;
const std::string kData = std::string(LOGSTAT_TEST_DATA_DIR);
const std::string kExpected = kData + "/../expected";

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

Stats sample_stats() {
    static const Buffer b = read_file(kData + "/sample.log");   // giu Buffer song suot chuong trinh test
    Stats st;
    process_buffer(b.view(), b.base(), b.size(), kMinute, st);
    return st;
}

std::string topk_csv(const TopKResult& r) {
    std::string s = "rank,key,count\n";
    for (std::size_t i = 0; i < r.size(); ++i) {
        s += std::to_string(i + 1) + "," + std::string(r[i].key) + "," + std::to_string(r[i].count) + "\n";
    }
    return s;
}

std::string windows_csv(const std::vector<WindowRow>& rows) {
    std::string s = "window_start,window_end,level_or_code,count\n";
    for (const auto& r : rows) {
        s += format_timestamp(r.start_ms) + "," + format_timestamp(r.end_ms) + "," +
             std::string(r.key) + "," + std::to_string(r.count) + "\n";
    }
    return s;
}

std::string totals_csv(const std::vector<WindowTotalRow>& rows) {
    std::string s = "window_start,window_end,count\n";
    for (const auto& r : rows) {
        s += format_timestamp(r.start_ms) + "," + format_timestamp(r.end_ms) + "," +
             std::to_string(r.count) + "\n";
    }
    return s;
}

std::string keys(const TopKResult& r) {
    std::string s;
    for (const auto& e : r) s += std::string(e.key) + ":" + std::to_string(e.count) + " ";
    return s;
}

}  // namespace

// ---------------- U-T1: top-k ----------------

TEST(ut1_hoa_tai_vi_tri_k) {
    const CountMap m{{"W301", 2}, {"OK", 5}, {"E404", 2}, {"E500", 3}, {"D100", 1}};
    CHECK_EQ(keys(topk(m, 3)), std::string("OK:5 E500:3 E404:2 "));   // E404 truoc W301
}

TEST(ut1_k_lon_hon_so_khoa_va_k_bang_1) {
    const CountMap m{{"b", 1}, {"a", 1}, {"c", 2}};
    CHECK_EQ(keys(topk(m, 100)), std::string("c:2 a:1 b:1 "));
    CHECK_EQ(keys(topk(m, 1)), std::string("c:2 "));
    CHECK(topk(CountMap{}, 3).empty());
}

TEST(ut1_thu_tu_byte) {
    // So sanh theo byte: "E10" < "E9" ('1' < '9'); chu hoa < chu thuong; '-' < '.' < so.
    const CountMap m{{"E9", 1}, {"E10", 1}, {"a", 1}, {"Z", 1}, {"-x", 1}, {".x", 1}, {"0", 1}};
    CHECK_EQ(keys(topk(m, 10)), std::string("-x:1 .x:1 0:1 E10:1 E9:1 Z:1 a:1 "));
}

TEST(ut1_ket_qua_khong_phu_thuoc_thu_tu_chen) {
    CountMap a, b;
    const char* ks[] = {"k1", "k2", "k3", "k4", "k5", "k6"};
    const std::uint64_t cs[] = {3, 3, 1, 3, 2, 2};
    for (int i = 0; i < 6; ++i) a[ks[i]] = cs[i];
    for (int i = 5; i >= 0; --i) b[ks[i]] = cs[i];
    for (std::size_t k = 1; k <= 6; ++k) CHECK(topk(a, k) == topk(b, k));
}

TEST(ut1_sample_khop_dap_an) {
    const Stats st = sample_stats();
    CHECK_EQ(topk_csv(topk(st.count_by_code, 3)), read_text(kExpected + "/sample/topk_code.csv"));
    CHECK_EQ(topk_csv(topk(st.count_by_user, 3)), read_text(kExpected + "/sample/topk_user.csv"));
    CHECK_EQ(topk_csv(topk(st.count_by_session, 3)), read_text(kExpected + "/sample/topk_session.csv"));
}

// ---------------- format_timestamp ----------------

TEST(uw_format_timestamp) {
    CHECK_EQ(format_timestamp(0), std::string("1970-01-01T00:00:00.000"));
    CHECK_EQ(format_timestamp(951827696789), std::string("2000-02-29T12:34:56.789"));
    CHECK_EQ(format_timestamp(1709251199999), std::string("2024-02-29T23:59:59.999"));
    CHECK_EQ(format_timestamp(253402300799999), std::string("9999-12-31T23:59:59.999"));
    // Khu hoi: parse(format(x)) == x tren nhieu moc (dau/cuoi thang, nam nhuan, the ky).
    const char* samples[] = {"1970-12-31T23:59:59.999", "1972-02-29T00:00:00.000", "1999-12-31T23:59:59.999",
                             "2000-01-01T00:00:00.000", "2026-12-01T10:05:10.000", "2100-02-28T12:00:00.001",
                             "2100-03-01T00:00:00.000", "2400-02-29T06:07:08.009"};
    for (const char* s : samples) {
        std::int64_t v = 0;
        CHECK(parse_timestamp(s, v) == Reason::Ok);
        CHECK_EQ(format_timestamp(v), std::string(s));
    }
}

// ---------------- U-W1: cua so ----------------

TEST(uw1_sample_windows_theo_code_khop_dap_an) {
    const Stats st = sample_stats();
    CHECK_EQ(windows_csv(build_window_rows(st, kMinute, WindowBy::Code)),
             read_text(kExpected + "/sample/windows.csv"));
}

TEST(uw1_sample_windows_theo_level_khop_dap_an) {
    const Stats st = sample_stats();
    CHECK_EQ(windows_csv(build_window_rows(st, kMinute, WindowBy::Level)),
             read_text(kExpected + "/sample_window_level/windows.csv"));
}

TEST(uw1_sample_windows_total_khop_dap_an) {
    const Stats st = sample_stats();
    CHECK_EQ(totals_csv(build_window_totals(st, kMinute)),
             read_text(kExpected + "/sample/windows_total.csv"));
}

TEST(uw1_bien_cua_so_5_phut) {
    // T08: 10:04:59.999 thuoc [10:00, 10:05); 10:05:00.000 thuoc [10:05, 10:10).
    Stats st;
    for (const char* t : {"2026-12-01T10:04:59.999", "2026-12-01T10:05:00.000"}) {
        Event e;
        parse_timestamp(t, e.ts_ms);
        e.level = Level::Info;
        e.code = "OK";
        update_counts(st, e, 5 * kMinute);
    }
    const auto rows = build_window_totals(st, 5 * kMinute);
    CHECK_EQ(rows.size(), std::size_t{2});
    if (rows.size() == 2) {
        CHECK_EQ(format_timestamp(rows[0].start_ms), std::string("2026-12-01T10:00:00.000"));
        CHECK_EQ(format_timestamp(rows[0].end_ms), std::string("2026-12-01T10:05:00.000"));
        CHECK_EQ(format_timestamp(rows[1].start_ms), std::string("2026-12-01T10:05:00.000"));
        CHECK_EQ(rows[0].count, std::uint64_t{1});
        CHECK_EQ(rows[1].count, std::uint64_t{1});
    }
}

TEST(uw1_khong_co_su_kien) {
    const Stats st;
    CHECK(build_window_rows(st, kMinute, WindowBy::Code).empty());
    CHECK(build_window_totals(st, kMinute).empty());
}
