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
