// report.hpp — in canh bao, bang tom tat console va dong benchmark (tai lieu 06 §2.6, §6.4, §7.1).
// Moi ham chi duoc goi SAU khi do thoi gian xong (khong in trong vung do — 13 §9).
#pragma once

#include <cstdio>
#include <string>

#include "output.hpp"
#include "stats.hpp"

namespace logstat {

// Cac dong canh bao malformed (toi da max_warnings, theo offset tang dan), moi dong ket thuc '\n':
//   canh bao: dong sai dinh dang tai byte offset <offset> (<Exx>: <mo ta>)
std::string warnings_text(const Stats& st);
void print_warnings(std::FILE* out, const Stats& st);          // thuong la stderr

// Bang tom tat 06 §6.4 (ASCII khong dau). out_dir rong hoac format "none" -> dong cuoi ghi khong ghi file.
std::string summary_text(const RunInfo& run, const Stats& st, const ResultTables& t,
                         const TimingMs* timing, const std::string& out_dir);
void print_summary(std::FILE* out, const RunInfo& run, const Stats& st, const ResultTables& t,
                   const TimingMs* timing, const std::string& out_dir);   // thuong la stdout

// --- File benchmark tho (06 §7.1) ---
// Cac truong ve lan chay do script benchmark/CLI cung cap.
struct BenchRowInfo {
    std::string run_id, utc_time, git_commit = "unknown", machine_id, compile_flags;
    std::string cache_state = "unknown", tag;
    int         rep = 0;
    int         exit_code = 0;
    std::string output_hash = "none";
};

// Dong header dung thu tu cot 06 §7.1 (khong co '\n').
const char* bench_header() noexcept;
// Mot dong du lieu (khong co '\n').
std::string bench_row(const BenchRowInfo& b, const RunInfo& run, const Stats& st,
                      std::size_t k, std::int64_t window_ms, const TimingMs& timing);
// Noi mot dong vao file; file chua co / rong thi ghi header truoc. Loi -> OutputError.
void append_bench_row(const std::string& path, const std::string& row);

}  // namespace logstat
