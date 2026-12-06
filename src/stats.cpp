// stats.cpp — cap nhat, gop va kiem tra bo dem (tai lieu 06 §5, 09 §3.5, 10 §4.4–4.6).
#include <algorithm>

#include "stats.hpp"

namespace logstat {

namespace {

std::uint64_t sum_map(const CountMap& m) {
    std::uint64_t s = 0;
    for (const auto& kv : m) s += kv.second;
    return s;
}

template <typename Map>
void add_map(Map& dst, const Map& src) {
    for (const auto& kv : src) dst[kv.first] += kv.second;   // khoa chua co -> tao voi 0 roi cong
}

std::string num(std::uint64_t v) { return std::to_string(v); }

}  // namespace

bool operator==(const Stats& a, const Stats& b) {
    return a.max_warnings == b.max_warnings &&
           a.physical_lines == b.physical_lines && a.blank_lines == b.blank_lines &&
           a.total_lines == b.total_lines && a.valid_events == b.valid_events &&
           a.malformed_lines == b.malformed_lines &&
           a.malformed_by_reason == b.malformed_by_reason &&
           a.count_by_level == b.count_by_level &&
           a.count_by_code == b.count_by_code && a.count_by_user == b.count_by_user &&
           a.count_by_session == b.count_by_session &&
           a.events_without_user == b.events_without_user &&
           a.events_without_session == b.events_without_session &&
           a.count_by_window_code == b.count_by_window_code &&
           a.count_by_window_level == b.count_by_window_level &&
           a.min_ts == b.min_ts && a.max_ts == b.max_ts &&
           a.warnings == b.warnings;
}

void update_counts(Stats& st, const Event& ev, std::int64_t window_ms) {
    const auto lv = static_cast<std::size_t>(ev.level);
    ++st.valid_events;
    ++st.count_by_level[lv];
    ++st.count_by_code[ev.code];                // operator[]: bam khoa mot lan, chua co thi tao 0
    if (ev.user.empty()) ++st.events_without_user;
    else                 ++st.count_by_user[ev.user];
    if (ev.session.empty()) ++st.events_without_session;
    else                    ++st.count_by_session[ev.session];

    const std::int64_t w = floor_div(ev.ts_ms, window_ms);
    ++st.count_by_window_code[WinKey{w, ev.code}];
    ++st.count_by_window_level[w][lv];          // mang moi duoc khoi tao toan 0

    if (ev.ts_ms < st.min_ts) st.min_ts = ev.ts_ms;
    if (ev.ts_ms > st.max_ts) st.max_ts = ev.ts_ms;
}

void add_warning(Stats& st, std::uint64_t offset, Reason reason) {
    if (st.max_warnings == 0) return;
    auto& v = st.warnings;
    if (v.size() == st.max_warnings && offset >= v.back().offset) return;   // khong lot vao nhom nho nhat
    const auto pos = std::upper_bound(v.begin(), v.end(), offset,
        [](std::uint64_t off, const Warning& w) { return off < w.offset; });
    v.insert(pos, Warning{offset, reason});
    if (v.size() > st.max_warnings) v.pop_back();
}

void process_buffer(std::string_view buf, std::size_t begin, std::size_t end,
                    std::int64_t window_ms, Stats& st) {
    std::size_t pos = begin;
    while (pos < end) {
        const std::size_t line_off = pos;               // offset dau dong, dung cho canh bao
        const std::string_view line = next_line(buf, pos);
        ++st.physical_lines;
        if (is_blank(line)) {                           // dong trong: khong tinh total, khong loi
            ++st.blank_lines;
            continue;
        }
        ++st.total_lines;
        Event ev;
        const Reason r = parse_line(line, ev);
        if (r != Reason::Ok) {
            ++st.malformed_lines;
            ++st.malformed_by_reason[static_cast<std::size_t>(r)];
            add_warning(st, line_off, r);               // chi ghi nho; in ra sau (ngoai vung do)
            continue;
        }
        update_counts(st, ev, window_ms);
    }
}

void merge_stats(Stats& dst, const Stats& src) {
    dst.physical_lines  += src.physical_lines;
    dst.blank_lines     += src.blank_lines;
    dst.total_lines     += src.total_lines;
    dst.valid_events    += src.valid_events;
    dst.malformed_lines += src.malformed_lines;
    for (std::size_t i = 0; i < dst.malformed_by_reason.size(); ++i) {
        dst.malformed_by_reason[i] += src.malformed_by_reason[i];
    }
    for (std::size_t i = 0; i < dst.count_by_level.size(); ++i) {
        dst.count_by_level[i] += src.count_by_level[i];
    }
    add_map(dst.count_by_code, src.count_by_code);
    add_map(dst.count_by_user, src.count_by_user);
    add_map(dst.count_by_session, src.count_by_session);
    dst.events_without_user    += src.events_without_user;
    dst.events_without_session += src.events_without_session;
    add_map(dst.count_by_window_code, src.count_by_window_code);
    for (const auto& kv : src.count_by_window_level) {
        auto& cell = dst.count_by_window_level[kv.first];
        for (std::size_t i = 0; i < cell.size(); ++i) cell[i] += kv.second[i];
    }
    dst.min_ts = std::min(dst.min_ts, src.min_ts);
    dst.max_ts = std::max(dst.max_ts, src.max_ts);
    for (const Warning& w : src.warnings) add_warning(dst, w.offset, w.reason);
}

std::vector<std::string> check_invariants(const Stats& st) {
    std::vector<std::string> err;
    auto expect = [&err](bool ok, const std::string& msg) { if (!ok) err.push_back(msg); };

    // I1, I2, I3
    expect(st.physical_lines == st.total_lines + st.blank_lines,
           "I1: physical_lines (" + num(st.physical_lines) + ") != total_lines + blank_lines (" +
           num(st.total_lines + st.blank_lines) + ")");
    expect(st.total_lines == st.valid_events + st.malformed_lines,
           "I2: total_lines (" + num(st.total_lines) + ") != valid_events + malformed_lines (" +
           num(st.valid_events + st.malformed_lines) + ")");
    std::uint64_t by_reason = 0;
    for (std::uint64_t c : st.malformed_by_reason) by_reason += c;
    expect(st.malformed_by_reason[0] == 0, "I3: malformed_by_reason[0] (Ok) phai bang 0");
    expect(by_reason == st.malformed_lines,
           "I3: tong malformed_by_reason (" + num(by_reason) + ") != malformed_lines (" +
           num(st.malformed_lines) + ")");

    // I5: tong theo code = tong theo level = tong cac cua so = valid_events (V1: selected = valid)
    std::uint64_t by_level = 0;
    for (std::uint64_t c : st.count_by_level) by_level += c;
    std::uint64_t by_window_code = 0;
    for (const auto& kv : st.count_by_window_code) by_window_code += kv.second;
    std::uint64_t by_window_total = 0;
    for (const auto& kv : st.count_by_window_level) {
        for (std::uint64_t c : kv.second) by_window_total += c;
    }
    expect(sum_map(st.count_by_code) == st.valid_events, "I5: tong count_by_code != valid_events");
    expect(by_level == st.valid_events, "I5: tong count_by_level != valid_events");
    expect(by_window_total == st.valid_events, "I5: tong windows_total != valid_events");
    expect(by_window_code == st.valid_events, "I5: tong windows theo code != valid_events");

    // I6
    expect(sum_map(st.count_by_user) + st.events_without_user == st.valid_events,
           "I6: tong count_by_user + events_without_user != valid_events");
    expect(sum_map(st.count_by_session) + st.events_without_session == st.valid_events,
           "I6: tong count_by_session + events_without_session != valid_events");

    // I7: voi moi cua so, tong theo code = tong theo level (= windows_total[w])
    std::unordered_map<std::int64_t, std::uint64_t> code_per_w;
    for (const auto& kv : st.count_by_window_code) code_per_w[kv.first.w] += kv.second;
    for (const auto& kv : st.count_by_window_level) {
        std::uint64_t total = 0;
        for (std::uint64_t c : kv.second) total += c;
        const auto it = code_per_w.find(kv.first);
        const std::uint64_t by_code = (it == code_per_w.end()) ? 0 : it->second;
        expect(by_code == total, "I7: cua so " + std::to_string(kv.first) +
                                 ": tong theo code != tong theo level");
    }
    expect(code_per_w.size() == st.count_by_window_level.size(),
           "I7: so cua so theo code != so cua so theo level");

    // min/max chi co nghia khi co su kien hop le
    if (st.valid_events > 0) {
        expect(st.min_ts <= st.max_ts, "min_ts > max_ts");
    }
    // Canh bao: khong qua gioi han va sap theo offset
    expect(st.warnings.size() <= st.max_warnings, "so canh bao vuot max_warnings");
    expect(std::is_sorted(st.warnings.begin(), st.warnings.end(),
                          [](const Warning& a, const Warning& b) { return a.offset < b.offset; }),
           "canh bao khong sap theo offset");
    return err;
}

}  // namespace logstat
