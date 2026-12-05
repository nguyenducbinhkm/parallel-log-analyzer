// test_harness.hpp: bo kiem thu don vi toi gian, tu viet (khong phu thuoc thu vien ngoai).
//
// Cach dung trong mot file tests/unit/test_<ten>.cpp:
//
//   #include "test_harness.hpp"
//   TEST(ten_ca_kiem_thu) {
//       CHECK(dieu_kien);
//       CHECK_EQ(gia_tri_thuc_te, gia_tri_mong_doi);
//   }
//
// Moi TEST tu dang ky vao danh sach luc khoi dong chuong trinh; tests/unit/main.cpp
// chay het, in ket qua va tra ma thoat khac 0 neu co ca that bai.
#pragma once

#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace testh {

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

// Danh sach ca kiem thu (bien tinh trong ham -> khoi tao truoc lan dung dau tien,
// tranh loi thu tu khoi tao bien toan cuc giua cac file).
inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

// So lan CHECK that bai trong ca dang chay.
inline int& current_failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back(TestCase{name, std::move(fn)});
    }
};

inline void report_failure(const char* file, int line, const std::string& msg) {
    ++current_failures();
    std::printf("    THAT BAI %s:%d: %s\n", file, line, msg.c_str());
}

template <typename T>
std::string to_text(const T& v) {
    std::ostringstream os;
    os << v;
    return os.str();
}

}  // namespace testh

#define TESTH_CONCAT2(a, b) a##b
#define TESTH_CONCAT(a, b) TESTH_CONCAT2(a, b)

#define TEST(name)                                                         \
    static void TESTH_CONCAT(test_fn_, name)();                            \
    static const ::testh::Registrar TESTH_CONCAT(test_reg_, name)(         \
        #name, &TESTH_CONCAT(test_fn_, name));                             \
    static void TESTH_CONCAT(test_fn_, name)()

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) ::testh::report_failure(__FILE__, __LINE__, #cond);   \
    } while (0)

#define CHECK_EQ(actual, expected)                                         \
    do {                                                                   \
        const auto& testh_a = (actual);                                    \
        const auto& testh_e = (expected);                                  \
        if (!(testh_a == testh_e)) {                                       \
            ::testh::report_failure(__FILE__, __LINE__,                    \
                std::string(#actual " == " #expected "  (thuc te: ") +     \
                ::testh::to_text(testh_a) + ", mong doi: " +               \
                ::testh::to_text(testh_e) + ")");                          \
        }                                                                  \
    } while (0)
