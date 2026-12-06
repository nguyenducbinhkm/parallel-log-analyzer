// Kiem thu xuat ket qua (tai lieu 15 TC-F1, TC-F7, TC-F8; 16 I-01): moi file CSV va stderr dung
// tren sample.log duoc so TUNG BYTE voi dap an tests/expected/ (chuc nang C2).
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "buffer.hpp"
#include "output.hpp"
#include "report.hpp"
#include "stats.hpp"
#include "test_harness.hpp"

using namespace logstat;
namespace fs = std::filesystem;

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

const Stats& sample_stats() {
    static const Buffer b = read_file(kData + "/sample.log");
    static const Stats st = [] {
        Stats s;
        process_buffer(b.view(), b.base(), b.size(), kMinute, s);
        return s;
    }();
    return st;
}

RunInfo sample_run() {
    RunInfo r;
    r.input = "tests/data/sample.log";
    r.input_bytes = 1315;
    return r;
}

std::size_t count_char(const std::string& s, char c) {
    return static_cast<std::size_t>(std::count(s.begin(), s.end(), c));
}

// Thu muc tam rieng cho test, xoa khi xong.
struct TempDir {
    fs::path path;
    explicit TempDir(const std::string& name) : path(fs::temp_directory_path() / name) {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

}  // namespace

TEST(out_csv_sample_khop_dap_an_tung_file) {
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Code);
    const CsvFiles files = build_csv_files(sample_stats(), t);
    CHECK_EQ(files.size(), std::size_t{9});
    for (const auto& f : files) {
        const std::string want = read_text(kExpected + "/sample/" + f.first);
        if (f.second != want) {
            testh::report_failure(__FILE__, __LINE__, "file khac dap an: " + f.first);
        }
        CHECK_EQ(count_char(f.second, '\r'), std::size_t{0});   // luon '\n'
    }
}

TEST(out_csv_windows_theo_level_khop_dap_an) {
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Level);
    CHECK_EQ(csv_windows(t.windows), read_text(kExpected + "/sample_window_level/windows.csv"));
}

TEST(out_stderr_canh_bao_khop_dap_an) {
    CHECK_EQ(warnings_text(sample_stats()), read_text(kExpected + "/sample/stderr.txt"));
}

TEST(out_csv_rong_chi_co_header) {
    const Stats empty;
    const ResultTables t = build_result_tables(empty, 3, kMinute, WindowBy::Code);
    const CsvFiles files = build_csv_files(empty, t);
    for (const auto& f : files) CHECK_EQ(count_char(f.second, '\n'), std::size_t{1});   // 06 §6.1
}

TEST(out_hash_fnv1a) {
    // Gia tri chuan cua FNV-1a 64: chuoi rong va "a".
    CHECK_EQ(output_hash({}), std::string("cbf29ce484222325"));
    CHECK_EQ(output_hash({{"x", "a"}}), std::string("af63dc4c8601ec8c"));
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Code);
    CsvFiles f = build_csv_files(sample_stats(), t);
    const std::string h = output_hash(f);
    CHECK_EQ(h, output_hash(build_csv_files(sample_stats(), t)));   // xac dinh
    f[0].second += "x";
    CHECK(output_hash(f) != h);                                       // doi noi dung -> doi hash
}

TEST(out_ghi_file_va_doc_lai) {
    TempDir d("logstat_test_out");
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Code);
    const CsvFiles files = build_csv_files(sample_stats(), t);
    write_csv_files((d.path / "cap1" / "cap2").string(), files);     // tao ca thu muc cha (luu y: khong dat ten "con", "nul", "aux"... — ten thiet bi danh rieng cua Windows)
    for (const auto& f : files) {
        CHECK_EQ(read_text((d.path / "cap1" / "cap2" / f.first).string()), f.second);
    }
}

TEST(out_loi_ghi_nem_OutputError) {
    TempDir d("logstat_test_out_err");
    fs::create_directories(d.path);
    { std::ofstream(d.path / "la_file") << "x"; }
    bool thrown = false;
    try {
        write_csv_files((d.path / "la_file").string(), {{"a.csv", "x\n"}});   // out_dir la mot file
    } catch (const OutputError& e) {
        thrown = std::string(e.what()).find("khong tao duoc thu muc output") != std::string::npos;
    }
    CHECK(thrown);
}

TEST(out_format_duration) {
    CHECK_EQ(format_duration(60000), std::string("1m"));
    CHECK_EQ(format_duration(300000), std::string("5m"));
    CHECK_EQ(format_duration(3600000), std::string("1h"));
    CHECK_EQ(format_duration(86400000), std::string("1d"));
    CHECK_EQ(format_duration(30000), std::string("30s"));
    CHECK_EQ(format_duration(1500), std::string("1500ms"));
}

TEST(out_summary_json_noi_dung) {
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Code);
    RunInfo run = sample_run();
    run.input = "C:\\du lieu\\sample.log";            // duong dan Windows -> phai escape '\'
    const std::string j = summary_json(run, sample_stats(), t, nullptr);
    const char* parts[] = {
        "\"schema_version\": \"1.0\"",
        "\"input\": \"C:\\\\du lieu\\\\sample.log\"",
        "\"physical_lines\": 20", "\"valid_events\": 14", "\"malformed_lines\": 5",
        "\"E01\": 1", "\"E03\": 0", "\"E11\": 1",
        "\"distinct_codes\": 6", "\"distinct_users\": 4", "\"distinct_sessions\": 5",
        "\"min_ts\": \"2026-12-01T10:00:05.120\"", "\"max_ts\": \"2026-12-01T10:05:10.000\"",
        "\"by_level\": {\"DEBUG\": 1, \"ERROR\": 5, \"FATAL\": 1, \"INFO\": 5, \"WARN\": 2}",
        "\"by_code\": {\"D100\": 1, \"E404\": 2, \"E500\": 3, \"E900\": 1, \"OK\": 5, \"W301\": 2}",
        "{\"rank\": 3, \"key\": \"E404\", \"count\": 2}",
        "\"start_ms\": 1796119200000, \"total\": 4, \"by\": {\"E500\": 2, \"OK\": 1, \"W301\": 1}",
        "\"start\": \"2026-12-01T10:05:00.000\"",
        "\"timing_ms\": {\"read\": null",
    };
    for (const char* p : parts) {
        if (j.find(p) == std::string::npos) testh::report_failure(__FILE__, __LINE__, std::string("thieu: ") + p);
    }
    CHECK(j.find("\"10:04") == std::string::npos);
    TimingMs tm;
    tm.measured = true;
    tm.read = 1.5;
    tm.parse_count = 2.25;
    const std::string j2 = summary_json(sample_run(), sample_stats(), t, &tm);
    CHECK(j2.find("\"read\": 1.500") != std::string::npos);
    CHECK(j2.find("\"compute\": 2.250") != std::string::npos);
}

TEST(out_summary_text_sample) {
    const ResultTables t = build_result_tables(sample_stats(), 3, kMinute, WindowBy::Code);
    const std::string want =
        "logstat 0.1.0 | mode=seq threads=1 chunks=1 | input=tests/data/sample.log (1315 byte)\n"
        "Dong      : vat ly=20 trong=1 tong=19 hop le=14 sai dinh dang=5 (E01=1 E02=1 E04=1 E05=1 E11=1)\n"
        "Khoa      : code=6 user=4 session=5 | khong user=2 khong session=3\n"
        "Top-3 code    : 1.OK(5) 2.E500(3) 3.E404(2)\n"
        "Top-3 user    : 1.alice(4) 2.bob(3) 3.carol(3)\n"
        "Top-3 session : 1.s02(3) 2.s03(3) 3.s01(2)\n"
        "Cua so 1m (theo code): 5 cua so co du lieu, tu 2026-12-01T10:00:00.000 den 2026-12-01T10:06:00.000\n"
        "  2026-12-01T10:00:00.000  4\n"
        "  2026-12-01T10:01:00.000  4\n"
        "  2026-12-01T10:02:00.000  3\n"
        "  2026-12-01T10:03:00.000  2\n"
        "  2026-12-01T10:05:00.000  1\n"
        "Ket qua da ghi vao: out/\n";
    CHECK_EQ(summary_text(sample_run(), sample_stats(), t, nullptr, "out"), want);
}

TEST(out_summary_text_nhieu_cua_so) {
    // 12 cua so 1 giay -> chi in 10, kem dong "... (con 2 cua so)".
    Stats st;
    for (int i = 0; i < 12; ++i) {
        Event e;
        e.ts_ms = 1000LL * i;
        e.code = "OK";
        update_counts(st, e, 1000);
    }
    const ResultTables t = build_result_tables(st, 3, 1000, WindowBy::Code);
    const std::string s = summary_text(sample_run(), st, t, nullptr, "out");
    CHECK(s.find("Cua so 1s (theo code): 12 cua so co du lieu") != std::string::npos);
    CHECK(s.find("  ... (con 2 cua so)\n") != std::string::npos);
}

TEST(out_bench_header_va_dong) {
    const std::string h = bench_header();
    CHECK_EQ(count_char(h, ','), std::size_t{32});          // 33 cot (06 §7.1)
    TimingMs tm;
    BenchRowInfo b;
    b.run_id = "r1";
    const std::string row = bench_row(b, sample_run(), sample_stats(), 3, kMinute, tm);
    CHECK_EQ(count_char(row, ','), std::size_t{32});
    TempDir d("logstat_test_bench");
    fs::create_directories(d.path);
    const std::string path = (d.path / "raw.csv").string();
    append_bench_row(path, row);
    append_bench_row(path, row);
    const std::string text = read_text(path);
    CHECK_EQ(count_char(text, '\n'), std::size_t{3});      // header 1 lan + 2 dong
    CHECK(text.rfind(h + "\n", 0) == 0);
}
