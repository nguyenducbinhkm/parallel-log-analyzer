// Kiem thu dau–cuoi ban tuan tu (tai lieu 16 I-01, I-20; 06 §8.7; 15 TC-F1, TC-F7, TC-F8).
// Duong ong giong chuong trinh chinh (12 §5): read_file -> run_seq -> check_invariants ->
// build_result_tables -> build_csv_files / warnings_text, roi so TUNG BYTE voi dap an C2.
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "buffer.hpp"
#include "engine.hpp"
#include "output.hpp"
#include "report.hpp"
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

struct TempFile {
    fs::path path;
    TempFile(const std::string& name, const std::string& bytes) : path(fs::temp_directory_path() / name) {
        std::ofstream out(path, std::ios::binary);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    ~TempFile() {
        std::error_code ec;
        fs::remove(path, ec);
    }
};

// Chay ca duong ong tren mot file, so 9 CSV voi dap an; tra ve so file khac.
int compare_with_expected(const std::string& path, std::string* warnings = nullptr) {
    const Buffer b = read_file(path);
    const Stats st = run_seq(b, kMinute, 10);
    const auto errs = check_invariants(st);
    for (const auto& e : errs) std::printf("    bat bien: %s\n", e.c_str());
    const ResultTables t = build_result_tables(st, 3, kMinute, WindowBy::Code);
    int diff = static_cast<int>(errs.size());
    for (const auto& f : build_csv_files(st, t)) {
        if (f.second != read_text(kExpected + "/sample/" + f.first)) {
            std::printf("    khac dap an: %s\n", f.first.c_str());
            ++diff;
        }
    }
    if (warnings) *warnings = warnings_text(st);
    return diff;
}

}  // namespace

TEST(seq_sample_dau_cuoi_khop_dap_an) {
    std::string warn;
    CHECK_EQ(compare_with_expected(kData + "/sample.log", &warn), 0);
    CHECK_EQ(warn, read_text(kExpected + "/sample/stderr.txt"));
}

TEST(seq_sample_window_level_khop_dap_an) {
    const Buffer b = read_file(kData + "/sample.log");
    const Stats st = run_seq(b, kMinute, 10);
    const ResultTables t = build_result_tables(st, 3, kMinute, WindowBy::Level);
    CHECK_EQ(csv_windows(t.windows), read_text(kExpected + "/sample_window_level/windows.csv"));
}

TEST(seq_bien_the_crlf) {
    // 06 §8.7: doi LF -> CRLF: moi CSV giong het, input 1335 byte, offset canh bao doi.
    std::string s = read_text(kData + "/sample.log");
    std::string crlf;
    for (char c : s) {
        if (c == '\n') crlf += '\r';
        crlf += c;
    }
    CHECK_EQ(crlf.size(), std::size_t{1335});
    const TempFile f("logstat_seq_crlf.log", crlf);
    std::string warn;
    CHECK_EQ(compare_with_expected(f.path.string(), &warn), 0);
    // Offset dong i trong ban CRLF = offset goc + (i - 1): dong 9, 13, 14, 18, 19.
    CHECK(warn.find("offset 543 (E01") != std::string::npos);
    CHECK(warn.find("offset 854 (E11") != std::string::npos);
    CHECK(warn.find("offset 895 (E04") != std::string::npos);
    CHECK(warn.find("offset 1179 (E05") != std::string::npos);
    CHECK(warn.find("offset 1210 (E02") != std::string::npos);
}

TEST(seq_bien_the_khong_lf_cuoi) {
    std::string s = read_text(kData + "/sample.log");
    s.pop_back();                                    // bo '\n' cuoi file (T02)
    const TempFile f("logstat_seq_nolf.log", s);
    CHECK_EQ(compare_with_expected(f.path.string()), 0);
}

TEST(seq_bien_the_bom) {
    const std::string s = "\xEF\xBB\xBF" + read_text(kData + "/sample.log");
    const TempFile f("logstat_seq_bom.log", s);
    std::string warn;
    CHECK_EQ(compare_with_expected(f.path.string(), &warn), 0);
    CHECK(warn.find("offset 538 (E01") != std::string::npos);   // +3 byte BOM
}

TEST(seq_file_rong_va_chi_dong_trong) {
    for (const std::string& content : {std::string(), std::string("\n\n  \t\n")}) {
        const TempFile f("logstat_seq_empty.log", content);
        const Buffer b = read_file(f.path.string());
        const Stats st = run_seq(b, kMinute, 10);
        CHECK(check_invariants(st).empty());
        CHECK_EQ(st.valid_events, std::uint64_t{0});
        CHECK_EQ(st.malformed_lines, std::uint64_t{0});
    }
}
