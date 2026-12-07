#include "engine.hpp"
#include "buffer.hpp" // lấy từ e sáng
#include "chunker.hpp"
#include "config.hpp"
#include "stats.hpp" // e sáng
#include "timer.hpp"

#include <stdexcept>
#include <string_view>
#include <vector>
#include <omp.h>

namespace logstat
{
    Stats run_par(const Buffer &buffer, const Config &config, PhaseTimes &times)
    {
        const std::string_view bytes(buffer.data(), buffer.size());
        const int count = config.threads > 0
                              ? config.threads
                              : omp_get_max_threads();

        if (count < 1)
        {
            throw std::invalid_argument("so luong luong khong hop le");
        }

        const auto chunks = make_chunks(bytes, static_cast<std::size_t>(count));
        if (chunks.empty())
            return Stats{};

        // Mỗi luồng cập nhật Stats riêng, không dùng map chung có khóa.
        std::vector<Stats> locals(static_cast<std::size_t>(count));

        {
            ScopedTimer timer(times.parse_count_seconds);
#pragma omp parallel num_threads(count) default(none) \
    shared(bytes, chunks, locals, config)
            {
                Stats &local =
                    locals[static_cast<std::size_t>(omp_get_thread_num())];

#pragma omp for schedule(static)
                for (std::ptrdiff_t i = 0;
                     i < static_cast<std::ptrdiff_t>(chunks.size()); ++i)
                {
                    const Chunk &c = chunks[static_cast<std::size_t>(i)];
                    process_buffer(bytes, c.begin, c.end,
                                   config.window_ms, local);
                }
            }
        }

        // sau khi rời vùng song song, gộp lai an toàn
        ScopedTimer timer(times.merge_seconds);
        Stats result{};
        for (const Stats &local : locals)
        {
            merge_stats(result, local);
        }
        return result;
    }
}