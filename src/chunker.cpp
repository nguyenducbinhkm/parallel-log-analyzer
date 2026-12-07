// logic chính của cách chia chunk
#include "chunker.hpp"
#include <algorithm>

namespace logstat
{
    std::vector<Chunk> make_chunks(std::string_view buffer,
                                   std::size_t desired_chunks)
    {
        std::vector<Chunk> chunks;
        const std::size_t size = buffer.size();
        if (size == 0)
            return chunks;

        desired_chunks = std::max<std::size_t>(1, desired_chunks);
        desired_chunks = std::min(desired_chunks, size);
        std::size_t begin = 0;
        chunks.reserve(desired_chunks);

        for (std::size_t i = 1; i < desired_chunks; ++i)
        {
            std::size_t boundary = (size / desired_chunks) * i;
            while (boundary < size && buffer[boundary - 1] != '\n')
                ++boundary;
            if (boundary >= size || boundary <= begin)
                continue;
            chunks.push_back({begin, boundary});
            begin = boundary;
        }

        if (begin < size)
            chunks.push_back({begin, size});
        return chunks;
    }
}