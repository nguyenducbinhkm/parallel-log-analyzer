#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace logstat {

// Doan [begin, end) tren buffer; begin luon la dau mot dong.
struct Chunk {
    std::size_t begin;
    std::size_t end;
};

// Chia [base, buffer.size()) thanh toi da desired_chunks doan lien tiep, phu kin, khong chong nhau,
// moi doan bat dau o dau dong. Bien duoc doi toi ngay sau '\n' gan nhat nen co the it doan hon yeu cau.
std::vector<Chunk> make_chunks(std::string_view buffer, std::size_t base, std::size_t desired_chunks);

// So doan can de moi doan khoang chunk_bytes byte.
std::size_t chunks_for_bytes(std::size_t data_bytes, std::size_t chunk_bytes);

}  // namespace logstat
