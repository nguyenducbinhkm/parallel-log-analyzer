// report.cpp — canh bao malformed, bang tom tat console, dong benchmark (tai lieu 06 §2.6, §6.4, §7.1).
#include <cstdio>
#include <fstream>

#include "report.hpp"

namespace logstat {

namespace {

std::string fixed3(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

std::string topk_line(const char* label, std::size_t k, const TopKResult& r) {
    std::string s = "Top-" + std::to_string(k) + " " + label + ":";
    for (std::size_t i = 0; i < r.size(); ++i) {
        s += " " + std::to_string(i + 1) + "." + std::string(r[i].key) + "(" + std::to_string(r[i].count) + ")";
    }
    return s + "\n";
}

}  // namespace

std::string warnings_text(const Stats& st) {
    std::string s;
    for (const Warning& w : st.warnings) {
        s += "canh bao: dong sai dinh dang tai byte offset " + std::to_string(w.offset) + " (" +
             reason_code(w.reason) + ": " + reason_message(w.reason) + ")\n";
    }
    return s;
}

void print_warnings(std::FILE* out, const Stats& st) {
    const std::string s = warnings_text(st);
    std::fwrite(s.data(), 1, s.size(), out);
}

std::string summary_text(const RunInfo& run, const Stats& st, const ResultTables& t,
                         const TimingMs* timing, const std::string& out_dir) {
    std::string s;
    s += std::string("logstat ") + LOGSTAT_VERSION + " | mode=" + run.mode + " threads=" +
         std::to_string(run.threads_used) + " chunks=" + std::to_string(run.chunks) + " | input=" + run.input +
         " (" + std::to_string(run.input_bytes) + " byte)\n";

    s += "Dong      : vat ly=" + std::to_string(st.physical_lines) + " trong=" + std::to_string(st.blank_lines) +
         " tong=" + std::to_string(st.total_lines) + " hop le=" + std::to_string(st.valid_events) +
         " sai dinh dang=" + std::to_string(st.malformed_lines);
    if (st.malformed_lines > 0) {
        s += " (";
        bool first = true;
        for (int r = 1; r < kReasonSlots; ++r) {
            const std::uint64_t c = st.malformed_by_reason[static_cast<std::size_t>(r)];
            if (c == 0) continue;
            if (!first) s += " ";
            s += std::string(reason_code(static_cast<Reason>(r))) + "=" + std::to_string(c);
            first = false;
        }
        s += ")";
    }
    s += "\n";

    s += "Khoa      : code=" + std::to_string(st.count_by_code.size()) + " user=" +
         std::to_string(st.count_by_user.size()) + " session=" + std::to_string(st.count_by_session.size()) +
         " | khong user=" + std::to_string(st.events_without_user) + " khong session=" +
         std::to_string(st.events_without_session) + "\n";

    s += topk_line("code    ", t.k, t.top_code);
    s += topk_line("user    ", t.k, t.top_user);
    s += topk_line("session ", t.k, t.top_session);

    const auto& w = t.window_totals;
    s += "Cua so " + format_duration(t.window_ms) + " (theo " +
         (t.window_by == WindowBy::Code ? "code" : "level") + "): " + std::to_string(w.size()) +
         " cua so co du lieu";
    if (!w.empty()) {
        s += ", tu " + format_timestamp(w.front().start_ms) + " den " + format_timestamp(w.back().end_ms);
    }
    s += "\n";
    constexpr std::size_t kShow = 10;                 // in toi da 10 cua so dau (06 §6.4)
    for (std::size_t i = 0; i < w.size() && i < kShow; ++i) {
        s += "  " + format_timestamp(w[i].start_ms) + "  " + std::to_string(w[i].count) + "\n";
    }
    if (w.size() > kShow) s += "  ... (con " + std::to_string(w.size() - kShow) + " cua so)\n";

    if (timing != nullptr && timing->measured) {
        s += "Thoi gian (ms): read=" + fixed3(timing->read) + " parse_count=" + fixed3(timing->parse_count) +
             " merge=" + fixed3(timing->merge) + " topk=" + fixed3(timing->topk) + " window=" +
             fixed3(timing->window) + " output=" + fixed3(timing->output) + " total=" + fixed3(timing->total) + "\n";
    }
    if (run.format == "none" || out_dir.empty()) {
        s += "Khong ghi file ket qua (--format none)\n";
    } else {
        s += "Ket qua da ghi vao: " + out_dir + "/\n";
    }
    return s;
}

void print_summary(std::FILE* out, const RunInfo& run, const Stats& st, const ResultTables& t,
                   const TimingMs* timing, const std::string& out_dir) {
    const std::string s = summary_text(run, st, t, timing, out_dir);
    std::fwrite(s.data(), 1, s.size(), out);
}

const char* bench_header() noexcept {
    return "run_id,utc_time,git_commit,machine_id,compile_flags,input_file,input_bytes,physical_lines,"
           "mode,strategy,schedule,merge,threads,chunks,k,window_ms,format,cache_state,rep,tag,exit_code,"
           "valid_events,malformed_lines,output_hash,t_read_ms,t_parse_count_ms,t_merge_ms,t_topk_ms,"
           "t_window_ms,t_output_ms,t_total_ms,t_compute_ms,peak_mem_bytes";
}

std::string bench_row(const BenchRowInfo& b, const RunInfo& run, const Stats& st,
                      std::size_t k, std::int64_t window_ms, const TimingMs& tm) {
    const std::string c = ",";
    return b.run_id + c + b.utc_time + c + b.git_commit + c + b.machine_id + c + b.compile_flags + c +
           run.input + c + std::to_string(run.input_bytes) + c + std::to_string(st.physical_lines) + c +
           run.mode + c + run.strategy + c + run.schedule + c + run.merge + c +
           std::to_string(run.threads_used) + c + std::to_string(run.chunks) + c + std::to_string(k) + c +
           std::to_string(window_ms) + c + run.format + c + b.cache_state + c + std::to_string(b.rep) + c +
           b.tag + c + std::to_string(b.exit_code) + c + std::to_string(st.valid_events) + c +
           std::to_string(st.malformed_lines) + c + b.output_hash + c +
           fixed3(tm.read) + c + fixed3(tm.parse_count) + c + fixed3(tm.merge) + c + fixed3(tm.topk) + c +
           fixed3(tm.window) + c + fixed3(tm.output) + c + fixed3(tm.total) + c + fixed3(tm.compute()) +
           c /* peak_mem_bytes: rong o V1 */;
}

void append_bench_row(const std::string& path, const std::string& row) {
    bool need_header = true;
    {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        if (in && in.tellg() > 0) need_header = false;
    }
    std::ofstream out(path, std::ios::binary | std::ios::app);
    if (!out) throw OutputError("khong ghi duoc file: " + path);
    if (need_header) out << bench_header() << '\n';
    out << row << '\n';
    if (!out) throw OutputError("khong ghi duoc file: " + path);
}

}  // namespace logstat
