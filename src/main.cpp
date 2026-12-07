#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <filesystem>
#include <new>
#include <string>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <process.h>
#define LOGSTAT_GETPID _getpid
#else
#include <unistd.h>
#define LOGSTAT_GETPID getpid
#endif

#include "buffer.hpp"
#include "config.hpp"
#include "engine.hpp"
#include "output.hpp"
#include "report.hpp"
#include "stats.hpp"
#include "timer.hpp"

using namespace logstat;

namespace {

std::string env_or(const char* name, const char* fallback) {
    const char* v = std::getenv(name);
    return (v != nullptr && *v != '\0') ? std::string(v) : std::string(fallback);
}

std::string utc_now() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char b[32];
    std::strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return b;
}

TimingMs to_ms(const PhaseTimes& t) {
    TimingMs m;
    m.measured = true;
    m.read = t.read_seconds * 1000;
    m.parse_count = t.parse_count_seconds * 1000;
    m.merge = t.merge_seconds * 1000;
    m.topk = t.topk_seconds * 1000;
    m.window = t.windows_seconds * 1000;
    m.output = t.output_seconds * 1000;
    m.total = t.total_seconds * 1000;
    return m;
}

int fail(int code, const std::string& message) {
    std::fprintf(stderr, "loi: %s\n", message.c_str());
    return code;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Giu nguyen '\n' khi in (khong doi thanh "\r\n") de so sanh stdout/stderr voi dap an.
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    Config config;
    std::string error;
    if (!parse_args(argc, argv, config, error)) {
        std::fprintf(stderr, "loi: %s\n%s", error.c_str(), usage_text());
        return 2;
    }
    if (config.show_help) {
        std::fputs(usage_text(), stdout);
        return 0;
    }
    if (config.show_version) {
        std::printf("logstat %s\n", LOGSTAT_VERSION);
        return 0;
    }
    if (config.mode == Mode::Sequential && config.threads_given) {
        std::fputs("canh bao: --threads bi bo qua o che do seq\n", stderr);
    }

    const std::string started = utc_now();
    PhaseTimes times;
    RunInfo run;
    run.input = config.input;
    run.format = config.format;
    run.mode = config.mode == Mode::Sequential ? "seq" : "par";
    run.threads_requested = config.mode == Mode::Sequential ? 1 : config.threads;

    try {
        const double t0 = now_seconds();

        Buffer buffer;
        {
            ScopedTimer timer(times.read_seconds);
            buffer = read_file(config.input);
        }
        run.input_bytes = buffer.size();

        Stats stats;
        if (config.mode == Mode::Sequential) {
            ScopedTimer timer(times.parse_count_seconds);
            stats = run_seq(buffer, config.window_ms, config.max_warnings);
        } else {
            ParInfo info;
            stats = run_par(buffer, config, times, info);
            run.threads_used = info.threads_used;
            run.chunks = info.chunks;
            if (run.threads_requested == 0) run.threads_requested = info.threads_used;
        }

        const auto violations = check_invariants(stats);
        if (!violations.empty()) return fail(1, "loi noi bo: " + violations.front());

        ResultTables tables;
        tables.k = config.k;
        tables.window_ms = config.window_ms;
        tables.window_by = config.window_by;
        {
            ScopedTimer timer(times.topk_seconds);
            tables.top_code = topk(stats.count_by_code, config.k);
            tables.top_user = topk(stats.count_by_user, config.k);
            tables.top_session = topk(stats.count_by_session, config.k);
        }
        {
            ScopedTimer timer(times.windows_seconds);
            tables.windows = build_window_rows(stats, config.window_ms, config.window_by);
            tables.window_totals = build_window_totals(stats, config.window_ms);
        }

        const bool want_csv = config.format == "csv" || config.format == "all";
        const bool want_json = config.format == "json" || config.format == "all";
        std::string hash = "none";
        {
            ScopedTimer timer(times.output_seconds);
            if (want_csv) {
                const CsvFiles files = build_csv_files(stats, tables);
                write_csv_files(config.out_dir, files);
                hash = output_hash(files);
            }
        }
        // summary.json ghi cuoi cung; thoi gian output/total do toi truoc khi ghi no.
        times.total_seconds = now_seconds() - t0;
        const TimingMs timing = to_ms(times);
        if (want_json) {
            write_csv_files(config.out_dir, {});
            write_text_file(config.out_dir + "/summary.json", summary_json(run, stats, tables, &timing));
        }

        print_warnings(stderr, stats);
        if (!config.quiet) {
            print_summary(stdout, run, stats, tables, &timing, config.format == "none" ? "" : config.out_dir);
        }
        if (!config.bench_append.empty()) {
            BenchRowInfo b;
            b.run_id = started + "_" + std::to_string(LOGSTAT_GETPID());
            b.utc_time = started;
            b.git_commit = env_or("LOGSTAT_GIT_COMMIT", "unknown");
            b.machine_id = env_or("LOGSTAT_MACHINE_ID", env_or("COMPUTERNAME", "unknown").c_str());
            b.compile_flags = LOGSTAT_COMPILE_FLAGS;
            b.cache_state = config.bench_cache;
            b.tag = config.bench_tag;
            b.rep = config.bench_rep;
            b.output_hash = hash;
            append_bench_row(config.bench_append,
                             bench_row(b, run, stats, config.k, config.window_ms, timing));
        }
        return 0;
    } catch (const InputError& e) {
        return fail(3, e.what());
    } catch (const OutputError& e) {
        return fail(4, e.what());
    } catch (const std::bad_alloc&) {
        std::error_code ec;
        const auto bytes = std::filesystem::file_size(config.input, ec);
        return fail(5, "khong du bo nho (file " + std::to_string(ec ? 0 : bytes) + " byte)");
    } catch (const std::exception& e) {
        return fail(1, std::string("loi noi bo: ") + e.what());
    }
}
