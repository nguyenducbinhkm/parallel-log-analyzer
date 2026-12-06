// output_json.cpp — noi dung summary.json (tai lieu 06 §6.3).
// Tu ghep chuoi JSON (khong dung thu vien ngoai): cau truc co dinh, khong can doc JSON.
#include <algorithm>
#include <cstdio>

#include "output.hpp"

namespace logstat {

namespace {

// Chuoi JSON co dau ngoac kep, escape ", \, ky tu dieu khien (vd. duong dan Windows co '\').
std::string jstr(std::string_view s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"':  o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\u%04x", c);
                    o += b;
                } else {
                    o += static_cast<char>(c);
                }
        }
    }
    o += '"';
    return o;
}

std::string jnum(std::uint64_t v) { return std::to_string(v); }

std::string jms(bool measured, double v) {
    if (!measured) return "null";
    char b[64];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

const char* window_by_name(WindowBy by) { return by == WindowBy::Code ? "code" : "level"; }

// {"k1": v1, "k2": v2} voi khoa sap theo byte.
std::string jobject_sorted(std::vector<std::pair<std::string_view, std::uint64_t>> kv) {
    std::sort(kv.begin(), kv.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::string o = "{";
    for (std::size_t i = 0; i < kv.size(); ++i) {
        if (i) o += ", ";
        o += jstr(kv[i].first) + ": " + jnum(kv[i].second);
    }
    return o + "}";
}

std::string jtopk(const TopKResult& r) {
    std::string o = "[";
    for (std::size_t i = 0; i < r.size(); ++i) {
        if (i) o += ", ";
        o += "{\"rank\": " + std::to_string(i + 1) + ", \"key\": " + jstr(r[i].key) +
             ", \"count\": " + jnum(r[i].count) + "}";
    }
    return o + "]";
}

}  // namespace

std::string summary_json(const RunInfo& run, const Stats& st, const ResultTables& t, const TimingMs* timing) {
    const bool has_ev = st.valid_events > 0;
    std::string j;
    j += "{\n";
    j += "  \"schema_version\": \"1.0\",\n";
    j += "  \"tool\": {\"name\": \"logstat\", \"version\": " + jstr(LOGSTAT_VERSION) +
         ", \"compile_flags\": " + jstr(LOGSTAT_COMPILE_FLAGS) + "},\n";

    // --- run ---
    j += "  \"run\": {\n";
    j += "    \"input\": " + jstr(run.input) + ", \"input_bytes\": " + jnum(run.input_bytes) + ",\n";
    j += "    \"mode\": " + jstr(run.mode) + ", \"threads_requested\": " + std::to_string(run.threads_requested) +
         ", \"threads_used\": " + std::to_string(run.threads_used) + ", \"chunks\": " + jnum(run.chunks) + ",\n";
    j += "    \"k\": " + jnum(t.k) + ", \"window_ms\": " + std::to_string(t.window_ms) +
         ", \"window_by\": " + jstr(window_by_name(t.window_by)) + ", \"format\": " + jstr(run.format) + ",\n";
    j += "    \"strategy\": " + jstr(run.strategy) + ", \"schedule\": " + jstr(run.schedule) +
         ", \"merge\": " + jstr(run.merge) + ", \"slide_ms\": null\n";
    j += "  },\n";

    // --- counts ---
    j += "  \"counts\": {\n";
    j += "    \"physical_lines\": " + jnum(st.physical_lines) + ", \"blank_lines\": " + jnum(st.blank_lines) +
         ", \"total_lines\": " + jnum(st.total_lines) + ",\n";
    j += "    \"valid_events\": " + jnum(st.valid_events) + ", \"malformed_lines\": " + jnum(st.malformed_lines) + ",\n";
    j += "    \"malformed_by_reason\": {";
    for (int r = 1; r < kReasonSlots; ++r) {        // du 11 khoa E01..E11, ke ca 0
        if (r > 1) j += ", ";
        j += jstr(reason_code(static_cast<Reason>(r))) + ": " + jnum(st.malformed_by_reason[static_cast<std::size_t>(r)]);
    }
    j += "},\n";
    j += "    \"filtered_out\": 0, \"selected_events\": " + jnum(st.valid_events) + ",\n";
    j += "    \"events_without_user\": " + jnum(st.events_without_user) +
         ", \"events_without_session\": " + jnum(st.events_without_session) + ",\n";
    j += "    \"distinct_codes\": " + jnum(st.count_by_code.size()) + ", \"distinct_users\": " +
         jnum(st.count_by_user.size()) + ", \"distinct_sessions\": " + jnum(st.count_by_session.size()) + ",\n";
    j += "    \"min_ts\": " + (has_ev ? jstr(format_timestamp(st.min_ts)) : std::string("null")) +
         ", \"max_ts\": " + (has_ev ? jstr(format_timestamp(st.max_ts)) : std::string("null")) + ",\n";
    std::vector<std::pair<std::string_view, std::uint64_t>> lv;
    for (int i = 0; i < kLevelCount; ++i) {
        const std::uint64_t c = st.count_by_level[static_cast<std::size_t>(i)];
        if (c > 0) lv.emplace_back(level_name(static_cast<Level>(i)), c);
    }
    j += "    \"by_level\": " + jobject_sorted(lv) + ",\n";
    j += "    \"by_code\": " + jobject_sorted({st.count_by_code.begin(), st.count_by_code.end()}) + "\n";
    j += "  },\n";

    // --- topk ---
    j += "  \"topk\": {\n";
    j += "    \"code\": " + jtopk(t.top_code) + ",\n";
    j += "    \"user\": " + jtopk(t.top_user) + ",\n";
    j += "    \"session\": " + jtopk(t.top_session) + "\n";
    j += "  },\n";

    // --- windows: moi cua so mot phan tu, "by" theo window_by ---
    j += "  \"windows\": [";
    std::size_t row = 0;
    for (std::size_t w = 0; w < t.window_totals.size(); ++w) {
        const WindowTotalRow& tot = t.window_totals[w];
        std::vector<std::pair<std::string_view, std::uint64_t>> by;
        while (row < t.windows.size() && t.windows[row].start_ms == tot.start_ms) {
            by.emplace_back(t.windows[row].key, t.windows[row].count);
            ++row;
        }
        j += (w ? ",\n    " : "\n    ");
        j += "{\"start\": " + jstr(format_timestamp(tot.start_ms)) + ", \"end\": " + jstr(format_timestamp(tot.end_ms)) +
             ", \"start_ms\": " + std::to_string(tot.start_ms) + ", \"total\": " + jnum(tot.count) +
             ", \"by\": " + jobject_sorted(by) + "}";
    }
    j += t.window_totals.empty() ? "],\n" : "\n  ],\n";

    // --- timing_ms ---
    const bool m = (timing != nullptr) && timing->measured;
    const TimingMs z;
    const TimingMs& tm = m ? *timing : z;
    j += "  \"timing_ms\": {\"read\": " + jms(m, tm.read) + ", \"parse_count\": " + jms(m, tm.parse_count) +
         ", \"merge\": " + jms(m, tm.merge) + ", \"topk\": " + jms(m, tm.topk) +
         ", \"window\": " + jms(m, tm.window) + ", \"output\": " + jms(m, tm.output) +
         ", \"total\": " + jms(m, tm.total) + ", \"compute\": " + jms(m, tm.compute()) + "}\n";
    j += "}\n";
    return j;
}

}  // namespace logstat
