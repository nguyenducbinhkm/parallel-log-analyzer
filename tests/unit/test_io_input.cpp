// Kiem thu doc file (io_input) va phan loai tung dong cua tests/data/sample.log (06 §8.2).
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "buffer.hpp"
#include "parser.hpp"
#include "test_harness.hpp"

using namespace logstat;
namespace fs = std::filesystem;

namespace {

const std::string kSample = std::string(LOGSTAT_TEST_DATA_DIR) + "/sample.log";

// Ghi file tam (nhi phan) trong thu muc tam cua he dieu hanh; xoa khi doi tuong bi huy.
struct TempFile {
    fs::path path;
    explicit TempFile(const std::string& name, const std::string& bytes)
        : path(fs::temp_directory_path() / name) {
        std::ofstream out(path, std::ios::binary);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    ~TempFile() {
        std::error_code ec;
        fs::remove(path, ec);
    }
};

}  // namespace

TEST(io_doc_sample_dung_kich_thuoc) {
    const Buffer b = read_file(kSample);
    CHECK_EQ(b.size(), std::size_t{1315});     // 06 §8.1
    CHECK_EQ(b.base(), std::size_t{0});        // khong BOM
}

TEST(io_phan_loai_tung_dong_sample) {
    // Bang 06 §8.2: dong 7 trong; dong loi 9/13/14/18/19 voi ma va offset tuong ung.
    const Buffer b = read_file(kSample);
    const std::string_view buf = b.view();
    std::size_t pos = b.base();
    int physical = 0, blank = 0, valid = 0;
    std::vector<std::string> errors;           // "<dong>:<ma>@<offset>"
    while (pos < buf.size()) {
        const std::size_t off = pos;
        const std::string_view line = next_line(buf, pos);
        ++physical;
        if (is_blank(line)) { ++blank; continue; }
        Event ev;
        const Reason r = parse_line(line, ev);
        if (r == Reason::Ok) {
            ++valid;
        } else {
            errors.push_back(std::to_string(physical) + ":" + reason_code(r) + "@" + std::to_string(off));
        }
    }
    CHECK_EQ(physical, 20);
    CHECK_EQ(blank, 1);
    CHECK_EQ(valid, 14);
    const std::vector<std::string> want = {"9:E01@535", "13:E11@842", "14:E04@882",
                                           "18:E05@1162", "19:E02@1192"};
    CHECK(errors == want);
    for (const auto& e : errors) std::printf("    %s\n", e.c_str());
}

TEST(io_bom_duoc_bo_qua) {
    const TempFile f("logstat_test_bom.log", "\xEF\xBB\xBF" "2026-12-01T10:00:00.000 INFO OK\n");
    const Buffer b = read_file(f.path.string());
    CHECK_EQ(b.base(), std::size_t{3});
    std::size_t pos = b.base();
    Event ev;
    CHECK(parse_line(next_line(b.view(), pos), ev) == Reason::Ok);
}

TEST(io_bom_khong_o_dau_file_khong_bo) {
    const TempFile f("logstat_test_bom2.log", "x\xEF\xBB\xBF");
    const Buffer b = read_file(f.path.string());
    CHECK_EQ(b.base(), std::size_t{0});
}

TEST(io_file_rong) {
    const TempFile f("logstat_test_empty.log", "");
    const Buffer b = read_file(f.path.string());
    CHECK_EQ(b.size(), std::size_t{0});
    CHECK_EQ(b.base(), std::size_t{0});
}

TEST(io_file_khong_ton_tai_nem_InputError) {
    bool thrown = false;
    try {
        (void)read_file("khong_co_file_nay_123.log");
    } catch (const InputError& e) {
        thrown = true;
        CHECK(std::string(e.what()).find("khong mo duoc file input") != std::string::npos);
    }
    CHECK(thrown);
}

TEST(io_crlf_giu_nguyen_byte) {
    // Che do nhi phan: \r\n khong bi doi -> kich thuoc doc duoc = kich thuoc file.
    const TempFile f("logstat_test_crlf.log", "a\r\nb\r\n");
    const Buffer b = read_file(f.path.string());
    CHECK_EQ(b.size(), std::size_t{6});
}
