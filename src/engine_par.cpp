#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <omp.h>

#include "chunker.hpp"
#include "config.hpp"
#include "engine.hpp"
#include "timer.hpp"

namespace logstat {

Stats run_par(const Buffer& buffer, const Config& config, PhaseTimes& times, ParInfo& info) {
    const std::string_view bytes = buffer.view();
    const int requested = config.threads > 0 ? config.threads : omp_get_max_threads();
    if (requested < 1) throw std::invalid_argument("so luong khong hop le");

    const std::size_t data_bytes = buffer.size() - buffer.base();
    const std::size_t desired = config.chunk_bytes > 0
        ? chunks_for_bytes(data_bytes, static_cast<std::size_t>(config.chunk_bytes))
        : static_cast<std::size_t>(requested) * config.chunks_per_thread;

    // Chia tu base de bo qua BOM giong ban tuan tu.
    const std::vector<Chunk> chunks = make_chunks(bytes, buffer.base(), desired);
    info.chunks = chunks.size();

    // Moi luong tu cap phat Stats cua minh: khong ghi chung, khong can khoa, cac bo dem cua
    // cac luong khong nam sat nhau trong bo nho (tranh false sharing).
    std::vector<std::unique_ptr<Stats>> locals(static_cast<std::size_t>(requested));
    int team = 1;
    const std::int64_t window_ms = config.window_ms;
    const std::size_t max_warnings = config.max_warnings;
    const std::ptrdiff_t n = static_cast<std::ptrdiff_t>(chunks.size());

    {
        ScopedTimer timer(times.parse_count_seconds);
#pragma omp parallel num_threads(requested) default(none) \
    shared(bytes, chunks, locals, team, window_ms, max_warnings, n)
        {
            const auto tid = static_cast<std::size_t>(omp_get_thread_num());
            locals[tid] = std::make_unique<Stats>(max_warnings);
            Stats& local = *locals[tid];
#pragma omp single
            team = omp_get_num_threads();

#pragma omp for schedule(static)
            for (std::ptrdiff_t i = 0; i < n; ++i) {
                const Chunk& c = chunks[static_cast<std::size_t>(i)];
                process_buffer(bytes, c.begin, c.end, window_ms, local);
            }
        }  // barrier ngam: moi luong da dem xong truoc khi gop
    }
    info.threads_used = team;

    ScopedTimer timer(times.merge_seconds);
    Stats result(max_warnings);
    for (const auto& local : locals) {
        if (local) merge_stats(result, *local);
    }
    return result;
}

}  // namespace logstat
