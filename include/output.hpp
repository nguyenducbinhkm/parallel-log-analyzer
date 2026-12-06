// output.hpp — xuat ket qua ra CSV va summary.json (tai lieu 06 §6.1–6.3, §7.1; 10 §4.9).
//
// Cach dung (chuong trinh chinh):
//   ResultTables t = build_result_tables(stats, k, window_ms, window_by);
//   CsvFiles csv   = build_csv_files(stats, t);
//   write_csv_files(out_dir, csv);                     // loi -> OutputError (exit 4)
//   write_text_file(out_dir + "/summary.json", summary_json(run, stats, t, &timing));
// Cac ham build_* tra ve chuoi -> kiem thu so tung byte voi dap an ma khong can ghi file.
#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "stats.hpp"
#include "topk.hpp"
#include "windows.hpp"

namespace logstat {

// Loi tao thu muc / ghi file output -> chuong trinh chinh doi thanh exit code 4 (06 §3.4).
class OutputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Cac bang ket qua tinh SAU KHI da gop Stats day du (top-k va cua so).
struct ResultTables {
    std::size_t                 k = 10;
    std::int64_t                window_ms = 60000;
    WindowBy                    window_by = WindowBy::Code;
    TopKResult                  top_code, top_user, top_session;
    std::vector<WindowRow>      windows;        // theo window_by
    std::vector<WindowTotalRow> window_totals;
};

ResultTables build_result_tables(const Stats& st, std::size_t k, std::int64_t window_ms, WindowBy by);

// Thong tin lan chay de ghi vao summary.json va bao cao console.
// Chuong trinh chinh dien tu Config (CLI) va engine.
struct RunInfo {
    std::string   input;                 // duong dan nhu nguoi dung truyen vao
    std::uint64_t input_bytes = 0;       // kich thuoc file, ke ca BOM
    std::string   mode = "seq";          // "seq" | "par"
    int           threads_requested = 1;
    int           threads_used = 1;
    std::uint64_t chunks = 1;
    std::string   format = "all";        // "csv" | "json" | "all" | "none"
    std::string   strategy = "local";    // V2; V1 ghi gia tri mac dinh
    std::string   schedule = "static";
    std::string   merge = "seq";
};

// Thoi gian cac pha (ms), 06 §5.7. measured = false -> ghi null trong JSON.
// Bo do thoi gian cua chuong trinh chinh (timer) doi PhaseTimes sang kieu nay.
struct TimingMs {
    bool   measured = false;
    double read = 0, parse_count = 0, merge = 0, topk = 0, window = 0, output = 0, total = 0;
    double compute() const noexcept { return parse_count + merge + topk + window; }
};

// Danh sach file CSV V1: (ten file, noi dung), sap theo ten file.
using CsvFiles = std::vector<std::pair<std::string, std::string>>;

// Tung file CSV theo 06 §6.2 (header + du lieu, '\n', thu tu xac dinh).
std::string csv_counts(const char* key_header, const CountMap& counts);   // sap theo khoa
std::string csv_levels(const Stats& st);
std::string csv_topk(const TopKResult& r);
std::string csv_windows(const std::vector<WindowRow>& rows);
std::string csv_window_totals(const std::vector<WindowTotalRow>& rows);

// 9 file CSV V1: counts_by_{code,level,session,user}, topk_{code,session,user}, windows, windows_total.
CsvFiles build_csv_files(const Stats& st, const ResultTables& t);

// Tao out_dir (ke ca thu muc cha) va ghi moi file o che do nhi phan (luon '\n').
void write_csv_files(const std::string& out_dir, const CsvFiles& files);
void write_text_file(const std::string& path, const std::string& content);

// Hash FNV-1a 64 bit cua noi dung cac file CSV noi theo thu tu ten file, dang 16 chu so hex
// (cot output_hash, 06 §7.1) — de xac nhan dau ra song song trung tuan tu.
std::string output_hash(const CsvFiles& files);

// Noi dung summary.json (06 §6.3). timing = nullptr hoac !measured -> cac truong thoi gian = null.
std::string summary_json(const RunInfo& run, const Stats& st, const ResultTables& t, const TimingMs* timing);

// Chuoi do dai cua so de hien thi: 60000 -> "1m", 3600000 -> "1h", 1500 -> "1500ms".
std::string format_duration(std::int64_t ms);

}  // namespace logstat
