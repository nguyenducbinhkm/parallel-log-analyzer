#include <string>
#include <string_view>
#include <vector>

#include "chunker.hpp"
#include "test_harness.hpp"

using namespace logstat;

namespace {

// Cac doan phai lien tiep, phu kin [base, size), moi doan bat dau o dau dong.
bool valid(std::string_view buf, std::size_t base, const std::vector<Chunk>& cs) {
    if (buf.size() <= base) return cs.empty();
    if (cs.empty() || cs.front().begin != base || cs.back().end != buf.size()) return false;
    for (std::size_t i = 0; i < cs.size(); ++i) {
        if (cs[i].begin >= cs[i].end) return false;
        if (i > 0 && cs[i].begin != cs[i - 1].end) return false;
        if (cs[i].begin > base && buf[cs[i].begin - 1] != '\n') return false;
    }
    return true;
}

}  // namespace

TEST(chunk_moi_so_doan_deu_hop_le) {
    const std::string buf = "aa\nbbbbbb\n\nc\ndddddddddddd\ne\r\nff";
    for (std::size_t base : {std::size_t{0}, std::size_t{3}}) {
        for (std::size_t want = 1; want <= 50; ++want) {
            if (!valid(buf, base, make_chunks(buf, base, want))) {
                testh::report_failure(__FILE__, __LINE__, "sai voi base=" + std::to_string(base) +
                                                          " want=" + std::to_string(want));
            }
        }
    }
}

TEST(chunk_khong_vuot_so_yeu_cau) {
    const std::string buf = "a\nb\nc\nd\n";
    CHECK(make_chunks(buf, 0, 2).size() <= 2);
    CHECK_EQ(make_chunks(buf, 0, 1).size(), std::size_t{1});
    CHECK_EQ(make_chunks(buf, 0, 4).size(), std::size_t{4});
}

TEST(chunk_mot_dong_dai_hon_chunk) {
    const std::string buf = std::string(100, 'x') + "\nshort\n";
    const auto cs = make_chunks(buf, 0, 10);
    CHECK(valid(buf, 0, cs));
    CHECK_EQ(cs.size(), std::size_t{2});
}

TEST(chunk_rong_va_chi_co_bom) {
    CHECK(make_chunks("", 0, 4).empty());
    CHECK(make_chunks("\xEF\xBB\xBF", 3, 4).empty());
}

TEST(chunk_theo_so_byte) {
    CHECK_EQ(chunks_for_bytes(100, 7), std::size_t{15});
    CHECK_EQ(chunks_for_bytes(100, 100), std::size_t{1});
    CHECK_EQ(chunks_for_bytes(0, 7), std::size_t{1});
}
