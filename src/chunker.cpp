#include <algorithm>

#include "chunker.hpp"

namespace logstat {

std::vector<Chunk> make_chunks(std::string_view buffer, std::size_t base, std::size_t desired_chunks) {
    std::vector<Chunk> chunks;
    const std::size_t size = buffer.size();
    if (base >= size) return chunks;

    const std::size_t len = size - base;
    desired_chunks = std::clamp<std::size_t>(desired_chunks, 1, len);
    chunks.reserve(desired_chunks);

    std::size_t begin = base;
    for (std::size_t i = 1; i < desired_chunks; ++i) {
        std::size_t boundary = base + len / desired_chunks * i + std::min(i, len % desired_chunks);
        if (boundary <= begin) continue;
        // Day bien toi dau dong ke tiep de khong cat doi dong nao.
        while (boundary < size && buffer[boundary - 1] != '\n') ++boundary;
        if (boundary >= size) break;
        chunks.push_back({begin, boundary});
        begin = boundary;
    }
    chunks.push_back({begin, size});
    return chunks;
}

std::size_t chunks_for_bytes(std::size_t data_bytes, std::size_t chunk_bytes) {
    if (data_bytes == 0 || chunk_bytes == 0) return 1;
    return (data_bytes + chunk_bytes - 1) / chunk_bytes;
}

}  // namespace logstat
