// topk.hpp — top-k theo quy tac hoa xac dinh (tai lieu 06 §5.4, 07 §4.6, 10 §4.7).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "stats.hpp"

namespace logstat {

struct TopKEntry {
    std::string_view key;
    std::uint64_t    count = 0;

    bool operator==(const TopKEntry& o) const noexcept { return key == o.key && count == o.count; }
};

// Danh sach toi da k phan tu, da sap theo better(); rank = vi tri + 1.
using TopKResult = std::vector<TopKEntry>;

// a dung TRUOC b trong bang xep hang: count giam dan, bang nhau thi key tang dan theo byte.
// Day la thu tu toan phan chat tren cac khoa khac nhau -> ket qua top-k la DUY NHAT,
// khong phu thuoc thu tu duyet bang bam hay cach gop o ban song song.
bool better(const TopKEntry& a, const TopKEntry& b) noexcept;

// Top-k cua mot bang dem. Chi goi SAU KHI da gop day du (06 §5.4: khong gop top-k cuc bo).
// k >= 1 (CLI da kiem tra); k > so khoa -> tra ve tat ca, da sap.
TopKResult topk(const CountMap& counts, std::size_t k);

}  // namespace logstat
