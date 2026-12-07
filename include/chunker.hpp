#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

namespace logstat
{
    struct Chunk // khai báo cấu trúc của chunk
    {
        std::size_t begin;
        std::size_t end;
    };

    // logic phần cắt log
    std::vector<Chunk> make_chunks(std::string_view buffer,
                                   std::size_t desired_chunks);
}