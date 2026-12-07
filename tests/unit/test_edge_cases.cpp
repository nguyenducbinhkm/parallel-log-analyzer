// Bo ca bien T01–T14 (tai lieu 02 §7.2, 16 I-02…I-15, 15 TC-F2): chay ban tuan tu dau–cuoi tren
// tung file tests/data/tNN_*.log voi tham so trong tests/expected/<ca>/params.txt, so TUNG BYTE
// 9 file CSV + canh bao voi dap an. Them cac kiem tra rieng cho T09, T11, T13.
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "buffer.hpp"
#include "engine.hpp"
#include "output.hpp"
#include "report.hpp"
#include "test_harness.hpp"

using namespace logstat;

namespace {

const std::string kData = std::string(LOGSTAT_TEST_DATA_DIR);
const std::string kExpected = kData + "/../expected";

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

// Doc params.txt dang "khoa=gia tri" (bo dong '#').
std::map<std::string, std::string> read_params(const std::string& path) {
    std::map<std::string, std::string> m;
    std::istringstream in(read_text(path));
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto eq = line.find('=');
        if (eq != std::string::npos) m[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return m;
}

std::int64_t duration_ms(const std::string& s) {     // "1m", "5m", "30s", "500ms", "1h"
    std::size_t i = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
    const std::int64_t n = std::stoll(s.substr(0, i));
    const std::string u = s.substr(i);
    if (u == "ms") return n;
    if (u == "s") return n * 1000;
    if (u == "m") return n * 60000;
    if (u == "h") return n * 3600000;
    return n * 86400000;                              // "d"
}

std::string base_name(const std::string& p) {
    const auto s = p.find_last_of("/\\");
    return s == std::string::npos ? p : p.substr(s + 1);
}

// Chay mot ca, tra ve so file khac dap an (in ten file khac).
int run_case(const std::string& name) {
    const std::string dir = kExpected + "/" + name;
    const auto p = read_params(dir + "/params.txt");
    const std::size_t k = static_cast<std::size_t>(std::stoul(p.at("k")));
    const std::int64_t w = duration_ms(p.at("window"));
    const WindowBy by = (p.at("window-by") == "level") ? WindowBy::Level : WindowBy::Code;
    const std::size_t maxw = static_cast<std::size_t>(std::stoul(p.at("max-warnings")));

    const Buffer b = read_file(kData + "/" + base_name(p.at("input")));
    const Stats st = run_seq(b, w, maxw);
    int bad = 0;
    for (const auto& e : check_invariants(st)) {
        std::printf("    %s: bat bien sai: %s\n", name.c_str(), e.c_str());
        ++bad;
    }
    const ResultTables t = build_result_tables(st, k, w, by);
    for (const auto& f : build_csv_files(st, t)) {
        if (f.second != read_text(dir + "/" + f.first)) {
            std::printf("    %s: khac dap an %s\n", name.c_str(), f.first.c_str());
            ++bad;
        }
    }
    if (warnings_text(st) != read_text(dir + "/stderr.txt")) {
        std::printf("    %s: khac dap an stderr.txt\n", name.c_str());
        ++bad;
    }
    return bad;
}

}  // namespace

// Moi ca mot TEST de bang ket qua chi ro ca nao sai.
#define EDGE_CASE(id, dir) TEST(edge_##id) { CHECK_EQ(run_case(dir), 0); }

EDGE_CASE(t01_file_rong, "t01_empty")
EDGE_CASE(t02_mot_dong_khong_lf, "t02_one_line_no_eol")
EDGE_CASE(t03_dong_trong_cuoi_file, "t03_trailing_blank_lines")
EDGE_CASE(t04_dong_loi_xen_ke, "t04_malformed_mix")
EDGE_CASE(t05_thieu_user_session, "t05_missing_user_session")
EDGE_CASE(t06_hoa_topk, "t06_topk_ties")
EDGE_CASE(t07_k_bang_1, "t07_k1")
EDGE_CASE(t07_k_lon_hon_so_khoa, "t07_k100")
EDGE_CASE(t08_bien_cua_so_5m, "t08_window_boundary_5m")
EDGE_CASE(t09_khong_theo_thu_tu, "t09_unsorted_time")
EDGE_CASE(t10_bien_chunk, "t10_chunk_boundaries")
EDGE_CASE(t11_it_dong, "t11_few_lines")
EDGE_CASE(t12_crlf, "t12_crlf")
EDGE_CASE(t13_phan_vi_du_topk_cuc_bo, "t13_topk_local_counterexample")
EDGE_CASE(t14_msg_dac_biet, "t14_msg_tricky")

TEST(edge_t09_giong_ban_da_sap_xep) {
    // Sap xep lai cac dong theo thoi gian -> moi CSV phai giong het ban khong sap xep (T09).
    const std::string text = read_text(kData + "/t09_unsorted_time.log");
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string l;
    while (std::getline(in, l)) lines.push_back(l);
    std::sort(lines.begin(), lines.end());           // timestamp o dau dong, cung do dai
    std::string sorted;
    for (const auto& x : lines) sorted += x + "\n";
    CHECK(sorted != text);                           // dam bao file goc that su khong theo thu tu
    const Buffer a(std::vector<char>(text.begin(), text.end()));
    const Buffer b(std::vector<char>(sorted.begin(), sorted.end()));
    const Stats sa = run_seq(a, 60000, 10), sb = run_seq(b, 60000, 10);
    const auto ta = build_result_tables(sa, 3, 60000, WindowBy::Code);
    const auto tb = build_result_tables(sb, 3, 60000, WindowBy::Code);
    CHECK(build_csv_files(sa, ta) == build_csv_files(sb, tb));
}

TEST(edge_t13_top1_la_C) {
    // Phan vi du 02 §5.4: nua dau A=10, C=9; nua sau B=10, C=9. Top-1 cuc bo moi nua la A, B
    // nhung tong C = 18 moi la lon nhat.
    const Buffer b = read_file(kData + "/t13_topk_local_counterexample.log");
    const Stats st = run_seq(b, 60000, 10);
    const TopKResult t = topk(st.count_by_code, 1);
    CHECK(t.size() == 1 && t[0].key == "C" && t[0].count == 18);
    // Neu chi tinh top-1 tren tung nua roi gop thi se SAI: kiem tra rang dieu do dung la xay ra.
    const auto view = b.view();
    const std::size_t half = view.find("ERROR B");              // dau dong B dau tien
    const std::size_t half_start = view.rfind('\n', half) + 1;
    Stats s1(10), s2(10);
    process_buffer(view, 0, half_start, 60000, s1);
    process_buffer(view, half_start, view.size(), 60000, s2);
    CHECK(topk(s1.count_by_code, 1)[0].key == "A");
    CHECK(topk(s2.count_by_code, 1)[0].key == "B");
}

TEST(edge_t11_so_dong) {
    const Buffer b = read_file(kData + "/t11_few_lines.log");
    const Stats st = run_seq(b, 60000, 10);
    CHECK_EQ(st.physical_lines, std::uint64_t{3});
    CHECK_EQ(st.valid_events, std::uint64_t{3});
}
