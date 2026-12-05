// Kiem thu don vi cho parser (tai lieu 16 §3: U-P1, U-P2, U-P3).
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "parser.hpp"
#include "test_harness.hpp"

using namespace logstat;

namespace {

std::int64_t ts_of(std::string_view token) {
    std::int64_t v = -1;
    const Reason r = parse_timestamp(token, v);
    return r == Reason::Ok ? v : -1;
}

Reason ts_reason(std::string_view token) {
    std::int64_t v = 0;
    return parse_timestamp(token, v);
}

std::string code_of(std::string_view line) {
    Event ev;
    return reason_code(parse_line(line, ev));
}

// Tach toan bo buffer thanh danh sach dong bang next_line.
std::vector<std::string> split_all(std::string_view buf) {
    std::vector<std::string> out;
    std::size_t pos = 0;
    while (pos < buf.size()) out.emplace_back(next_line(buf, pos));
    return out;
}

}  // namespace

// ---------------- U-P1: parse_timestamp ----------------

TEST(up1_timestamp_gia_tri_epoch) {
    // Gia tri tham chieu tinh bang thu vien datetime cua Python (doc lap voi ma C++).
    CHECK_EQ(ts_of("1970-01-01T00:00:00.000"), std::int64_t{0});
    CHECK_EQ(ts_of("1970-01-02T00:00:00.001"), std::int64_t{86400001});
    CHECK_EQ(ts_of("2000-02-29T12:34:56.789"), std::int64_t{951827696789});
    CHECK_EQ(ts_of("2000-03-01T00:00:00.000"), std::int64_t{951868800000});
    CHECK_EQ(ts_of("2024-02-29T23:59:59.999"), std::int64_t{1709251199999});
    CHECK_EQ(ts_of("2026-12-01T10:00:05.120"), std::int64_t{1796119205120});
    CHECK_EQ(ts_of("2100-03-01T00:00:00.000"), std::int64_t{4107542400000});
    CHECK_EQ(ts_of("9999-12-31T23:59:59.999"), std::int64_t{253402300799999});
}

TEST(up1_timestamp_khong_mili_giay) {
    CHECK_EQ(ts_of("2026-12-01T10:01:45"), ts_of("2026-12-01T10:01:45.000"));
}

TEST(up1_timestamp_sai_mau_E01) {
    CHECK(ts_reason("2026-12-01") == Reason::BadTsFormat);               // thieu phan gio
    CHECK(ts_reason("2026-12-01 10:15:32") == Reason::BadTsFormat);       // dau cach thay T
    CHECK(ts_reason("2026-12-01T10:15:32.1") == Reason::BadTsFormat);     // ms 1 chu so
    CHECK(ts_reason("2026-12-01T10:15:32.12") == Reason::BadTsFormat);    // ms 2 chu so
    CHECK(ts_reason("2026-12-01T10:15:32.1234") == Reason::BadTsFormat);  // ms 4 chu so
    CHECK(ts_reason("2026-12-01T10:15:32.123Z") == Reason::BadTsFormat);  // hau to Z (9.3)
    CHECK(ts_reason("2026-12-01T17:15:32.123+07:00") == Reason::BadTsFormat);
    CHECK(ts_reason("1701425732") == Reason::BadTsFormat);
    CHECK(ts_reason("2026/12/01T10:15:32") == Reason::BadTsFormat);
    CHECK(ts_reason("2026-1a-01T10:15:32") == Reason::BadTsFormat);
    CHECK(ts_reason("") == Reason::BadTsFormat);
}

TEST(up1_timestamp_sai_gia_tri_E02) {
    CHECK(ts_reason("2026-13-01T10:15:32.123") == Reason::BadTsValue);    // thang 13
    CHECK(ts_reason("2026-00-01T10:15:32.123") == Reason::BadTsValue);
    CHECK(ts_reason("2026-02-29T10:15:32.123") == Reason::BadTsValue);    // 2026 khong nhuan
    CHECK(ts_reason("2100-02-29T00:00:00") == Reason::BadTsValue);        // 2100 khong nhuan
    CHECK(ts_reason("2026-04-31T00:00:00") == Reason::BadTsValue);
    CHECK(ts_reason("2026-12-00T00:00:00") == Reason::BadTsValue);
    CHECK(ts_reason("2026-12-01T24:00:00") == Reason::BadTsValue);
    CHECK(ts_reason("2026-12-01T10:60:00") == Reason::BadTsValue);
    CHECK(ts_reason("2026-12-01T10:15:60") == Reason::BadTsValue);        // khong nhan giay nhuan
    CHECK(ts_reason("1969-12-31T23:59:59.999") == Reason::BadTsValue);    // truoc 1970
    CHECK(ts_reason("2028-02-29T00:00:00") == Reason::Ok);                // 2028 nhuan
    CHECK(ts_reason("2000-02-29T00:00:00") == Reason::Ok);                // 2000 nhuan
}

// ---------------- U-P2: parse_line ----------------

TEST(up2_dong_hop_le_day_du) {
    Event ev;
    const Reason r = parse_line(
        "2026-12-01T10:15:32.123 ERROR E500 user=u123 session=s9f8 msg=\"Database timeout\"", ev);
    CHECK(r == Reason::Ok);
    CHECK(ev.level == Level::Error);
    CHECK_EQ(ev.code, std::string_view("E500"));
    CHECK_EQ(ev.user, std::string_view("u123"));
    CHECK_EQ(ev.session, std::string_view("s9f8"));
    CHECK_EQ(ev.ts_ms, ts_of("2026-12-01T10:15:32.123"));
}

TEST(up2_vi_du_hop_le_06_2_7) {
    const char* lines[] = {
        "2026-12-01T10:15:33.004 INFO  OK   user=u042 session=s1a2 msg=\"Login success\"",
        "2026-12-01T10:15:40.871 WARN W301 user=- session=- msg=\"Disk usage 85%\"",
        "2026-12-01T10:15:41 INFO OK user=u042 session=s1a2",
        "2026-12-01T10:15:42.000 DEBUG D100 msg=\"no user, no session\"",
        "2026-12-01T10:15:43.000 INFO OK user=u.042-x session=S_77",
        "2026-12-01T10:15:44.500\tFATAL\tE900\tuser=root\tmsg=\"tab, msg chua user=x \\\"quoted\\\"\"",
        "2026-12-01T10:15:45.000 INFO OK   ",          // khoang trang cuoi dong
    };
    for (const char* l : lines) {
        CHECK_EQ(code_of(l), std::string("OK"));
    }
}

TEST(up2_user_session_vang_hoac_gach) {
    Event ev;
    CHECK(parse_line("2026-12-01T10:15:40.871 WARN W301 user=- session=- msg=\"x\"", ev) == Reason::Ok);
    CHECK(ev.user.empty());
    CHECK(ev.session.empty());
    CHECK(parse_line("2026-12-01T10:03:20.300 WARN W301 user=alice session=- msg=\"x\"", ev) == Reason::Ok);
    CHECK_EQ(ev.user, std::string_view("alice"));
    CHECK(ev.session.empty());
    CHECK(parse_line("2026-12-01T10:03:05.000 INFO OK msg=\"health check\"", ev) == Reason::Ok);
    CHECK(ev.user.empty());
    CHECK(ev.session.empty());
}

TEST(up2_msg_chua_chuoi_giong_truong) {
    // T14: noi dung msg khong duoc lam thay doi user/session that.
    Event ev;
    CHECK(parse_line("2026-12-01T10:02:10.010 INFO OK user=bob session=s02 "
                     "msg=\"user=eve session=s99 inside message\"", ev) == Reason::Ok);
    CHECK_EQ(ev.user, std::string_view("bob"));
    CHECK_EQ(ev.session, std::string_view("s02"));
}

TEST(up2_vi_du_khong_hop_le_06_2_7) {
    struct Case { const char* line; const char* code; };
    const Case cases[] = {
        {"2026-12-01 10:15:32.123 ERROR E500 user=u1 session=s1", "E01"},
        {"2026-12-01T10:15:32.1 ERROR E500", "E01"},
        {"2026-12-01T10:15:32.123Z ERROR E500", "E01"},
        {"2026-12-01T17:15:32.123+07:00 ERROR E500", "E01"},
        {"2026-02-30T10:15:32.123 ERROR E500", "E02"},
        {"2026-12-01T10:15:32.123", "E03"},
        {"2026-12-01T10:15:32.123   ", "E03"},
        {"2026-12-01T10:15:32.123 Error E500 user=u1", "E04"},
        {"2026-12-01T10:15:32.123 info OK", "E04"},
        {"2026-12-01T10:15:32.123 WARNING W1", "E04"},
        {"2026-12-01T10:15:32.123 ERROR", "E05"},
        {"2026-12-01T10:15:32.123 ERROR e500 user=u1", "E06"},
        {"2026-12-01T10:15:32.123 ERROR HTTP-500", "E06"},
        {"2026-12-01T10:15:32.123 ERROR -", "E06"},
        {"2026-12-01T10:15:32.123 ERROR ABCDEFGHIJKLMNOPQ", "E06"},   // 17 ky tu
        {"2026-12-01T10:15:32.123 ERROR E500 user= session=s1", "E07"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=a@b", "E07"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=u1 session=s/1", "E08"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=u1 session=", "E08"},
        {"2026-12-01T10:15:32.123 ERROR E500 session=s1 user=u1", "E09"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=u1 msg=Timeout", "E09"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=u1 user=u2", "E09"},
        {"2026-12-01T10:15:32.123 ERROR E500 user=a b", "E09"},
        {"2026-12-01T10:15:32.123 ERROR E500 ip=1.2.3.4", "E09"},
        {"2026-12-01T10:15:32.123 ERROR E500 USER=u1", "E09"},
        {"    at com.example.Db.query(Db.java:42)", "E11"},
        {"\tat com.example.Db.query(Db.java:42)", "E11"},
        {"Caused by: java.io.IOException", "E01"},
    };
    for (const Case& c : cases) {
        const std::string got = code_of(c.line);
        if (got != c.code) {
            testh::report_failure(__FILE__, __LINE__,
                std::string("dong: ") + c.line + "  thuc te: " + got + ", mong doi: " + c.code);
        }
    }
}

TEST(up2_gioi_han_do_dai) {
    // code dung 16 ky tu hop le; id dung 64 ky tu hop le, 65 ky tu sai.
    CHECK_EQ(code_of("2026-12-01T10:15:32.123 ERROR ABCDEFGHIJKLMNOP"), std::string("OK"));
    const std::string id64(64, 'a');
    CHECK_EQ(code_of("2026-12-01T10:15:32.123 INFO OK user=" + id64), std::string("OK"));
    CHECK_EQ(code_of("2026-12-01T10:15:32.123 INFO OK user=" + id64 + "a"), std::string("E07"));
    // Dong dung 4096 byte hop le, 4097 byte -> E10.
    const std::string head = "2026-12-01T10:15:32.123 INFO OK msg=\"";
    const std::string l4096 = head + std::string(kMaxLineLength - head.size(), 'x');
    CHECK_EQ(l4096.size(), kMaxLineLength);
    CHECK_EQ(code_of(l4096), std::string("OK"));
    CHECK_EQ(code_of(l4096 + "x"), std::string("E10"));
    // E10 duoc kiem tra truoc E11 (thu tu 06 §2.5).
    CHECK_EQ(code_of(" " + l4096), std::string("E10"));
}

TEST(up2_ma_va_thong_diep_loi) {
    CHECK_EQ(std::string(reason_code(Reason::BadTsFormat)), std::string("E01"));
    CHECK_EQ(std::string(reason_code(Reason::LeadingWhitespace)), std::string("E11"));
    // Thong diep phai khop dap an tests/expected/sample/stderr.txt (06 §8.6).
    CHECK_EQ(std::string(reason_message(Reason::BadTsFormat)), std::string("timestamp sai mau"));
    CHECK_EQ(std::string(reason_message(Reason::BadTsValue)), std::string("gia tri thoi gian khong hop le"));
    CHECK_EQ(std::string(reason_message(Reason::BadLevel)), std::string("level khong hop le"));
    CHECK_EQ(std::string(reason_message(Reason::MissingCode)), std::string("thieu code"));
    CHECK_EQ(std::string(reason_message(Reason::LeadingWhitespace)),
             std::string("dong bat dau bang khoang trang"));
}

// ---------------- U-P3: next_line, is_blank ----------------

TEST(up3_next_line_lf_crlf_va_dong_cuoi) {
    const std::vector<std::string> a = split_all("a\nbb\r\nccc");    // tron LF / CRLF, cuoi khong LF
    CHECK_EQ(a.size(), std::size_t{3});
    if (a.size() == 3) {
        CHECK_EQ(a[0], std::string("a"));
        CHECK_EQ(a[1], std::string("bb"));
        CHECK_EQ(a[2], std::string("ccc"));
    }
    // File ket thuc bang LF khong tao them dong rong.
    CHECK_EQ(split_all("x\ny\n").size(), std::size_t{2});
    // Nhieu dong trong lien tiep van la dong rieng.
    const std::vector<std::string> b = split_all("x\n\n\r\n \t\ny");
    CHECK_EQ(b.size(), std::size_t{5});
    // CR o giua dong la byte binh thuong; chi bo mot CR cuoi.
    const std::vector<std::string> c = split_all("a\rb\r\r\n");
    CHECK_EQ(c.size(), std::size_t{1});
    if (c.size() == 1) CHECK_EQ(c[0], std::string("a\rb\r"));
}

TEST(up3_next_line_cap_nhat_pos) {
    const std::string_view buf = "ab\ncd";
    std::size_t pos = 0;
    CHECK_EQ(next_line(buf, pos), std::string_view("ab"));
    CHECK_EQ(pos, std::size_t{3});
    CHECK_EQ(next_line(buf, pos), std::string_view("cd"));
    CHECK_EQ(pos, std::size_t{5});
    // Bat dau giua buffer (nhu dau mot chunk o ban song song).
    pos = 3;
    CHECK_EQ(next_line(buf, pos), std::string_view("cd"));
}

TEST(up3_is_blank) {
    CHECK(is_blank(""));
    CHECK(is_blank("   "));
    CHECK(is_blank(" \t \t"));
    CHECK(!is_blank(" x "));
    CHECK(!is_blank("\r"));        // CR le khong phai khoang trang (06 §2.4)
}
