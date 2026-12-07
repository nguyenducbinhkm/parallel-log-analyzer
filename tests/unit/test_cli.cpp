#include <string>
#include <vector>

#include "config.hpp"
#include "test_harness.hpp"

using namespace logstat;

namespace {

bool run(std::vector<const char*> args, Config& c, std::string& err) {
    args.insert(args.begin(), "logstat");
    return parse_args(static_cast<int>(args.size()), args.data(), c, err);
}

std::string error_of(std::vector<const char*> args) {
    Config c;
    std::string err;
    return run(std::move(args), c, err) ? std::string("OK") : err;
}

}  // namespace

TEST(cli_mac_dinh) {
    Config c;
    std::string err;
    CHECK(run({"--input", "a.log"}, c, err));
    CHECK(c.mode == Mode::Parallel);
    CHECK_EQ(c.out_dir, std::string("out"));
    CHECK_EQ(c.k, std::size_t{10});
    CHECK_EQ(c.window_ms, std::int64_t{60000});
    CHECK_EQ(c.format, std::string("all"));
    CHECK_EQ(c.max_warnings, std::size_t{10});
    CHECK_EQ(c.chunks_per_thread, std::size_t{1});
}

TEST(cli_doc_du_tham_so) {
    Config c;
    std::string err;
    CHECK(run({"--input=x.log", "--mode", "seq", "--threads", "4", "--k", "3", "--window", "5m",
               "--window-by", "level", "--out-dir", "o", "--format", "csv", "--max-warnings", "0",
               "--chunks-per-thread", "8", "--chunk-bytes", "64", "--quiet", "--bench-append", "r.csv",
               "--bench-rep", "2", "--bench-cache", "warm", "--bench-tag", "size=1e4"}, c, err));
    CHECK(c.mode == Mode::Sequential && c.threads == 4 && c.threads_given);
    CHECK_EQ(c.window_ms, std::int64_t{300000});
    CHECK(c.window_by == WindowBy::Level && c.quiet);
    CHECK_EQ(c.chunk_bytes, std::uint64_t{64});
    CHECK_EQ(c.bench_rep, 2);
}

TEST(cli_thong_bao_loi) {
    CHECK_EQ(error_of({"--k", "3"}), std::string("thieu tham so bat buoc --input"));
    CHECK_EQ(error_of({"--input", "a", "--thread", "2"}), std::string("tuy chon khong ro: --thread"));
    CHECK_EQ(error_of({"--input", "a", "--k", "3", "--k", "4"}), std::string("tuy chon bi lap: --k"));
    CHECK_EQ(error_of({"--input", "a", "--threads", "abc"}),
             std::string("--threads khong hop le: 'abc' (can so nguyen 1..1024)"));
    CHECK_EQ(error_of({"--input", "a", "--mode", "parallel"}),
             std::string("--mode khong hop le: 'parallel' (chi nhan seq hoac par)"));
    CHECK_EQ(error_of({"--input", "a", "--window", "5x"}),
             std::string("--window khong hop le: '5x' (vi du hop le: 500ms, 30s, 1m, 1h)"));
    CHECK(error_of({"--input", "a", "--k", "0"}) != "OK");
    CHECK(error_of({"--input", "a", "--threads", "0"}) != "OK");
    CHECK(error_of({"--input", "a", "--format", "xml"}) != "OK");
    CHECK(error_of({"--input", "a", "--bench-tag", "a,b"}) != "OK");
    CHECK_EQ(error_of({"--input"}), std::string("thieu gia tri cho --input"));
}

TEST(cli_help_version_khong_can_input) {
    Config c;
    std::string err;
    CHECK(run({"--help"}, c, err) && c.show_help);
    Config d;
    CHECK(run({"--version"}, d, err) && d.show_version);
}

TEST(cli_duration) {
    std::int64_t ms = 0;
    CHECK(parse_duration("500ms", ms) && ms == 500);
    CHECK(parse_duration("1h", ms) && ms == 3600000);
    CHECK(parse_duration("1d", ms) && ms == 86400000);
    CHECK(!parse_duration("0m", ms));
    CHECK(!parse_duration("m", ms));
    CHECK(!parse_duration("10", ms));
}
