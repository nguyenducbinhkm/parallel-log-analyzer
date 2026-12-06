// topk.cpp — top-k bang chep sang mang + partial_sort (tai lieu 07 §4.6, 10 §3 D9).
#include <algorithm>

#include "topk.hpp"

namespace logstat {

bool better(const TopKEntry& a, const TopKEntry& b) noexcept {
    if (a.count != b.count) return a.count > b.count;
    // string_view::compare so sanh nhu memcmp (theo byte) -> dung thu tu 06 §1.
    return a.key < b.key;
}

TopKResult topk(const CountMap& counts, std::size_t k) {
    TopKResult v;
    v.reserve(counts.size());
    for (const auto& kv : counts) v.push_back(TopKEntry{kv.first, kv.second});
    const std::size_t m = std::min(k, v.size());
    // Chi sap m phan tu dau: O(K log m) thay vi O(K log K) khi sap toan bo.
    std::partial_sort(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(m), v.end(), better);
    v.resize(m);
    return v;
}

}  // namespace logstat
