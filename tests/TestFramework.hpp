#pragma once

// Minimal, dependency-free test framework used by the mm-plus test suites.
// Each MM_TEST body runs once; failures throw and are reported by runAll().
// Swap for GoogleTest later if the project starts vendoring dependencies.

#include <cstdint>
#include <functional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mmtest {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

std::vector<TestCase>& registry();
int runAll();

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn);
};

#define MM_TEST(name)                                                        \
    static void test_##name();                                               \
    static ::mmtest::Registrar reg_##name(#name, test_##name);               \
    static void test_##name()

// Report a failure at a specific file/line and abort the current test.
[[noreturn]] void fail(const char* file, int line, const std::string& message);

// Printable representation used by the check macros. The fallback template
// is only viable for types that ostream can print; string-ish and char32_t
// get dedicated overloads for nicer output.
template <typename T>
auto repr(const T& value)
    -> decltype(std::declval<std::ostringstream&>() << value, std::string()) {
    std::ostringstream os;
    os << value;
    return os.str();
}

inline std::string repr(const std::string& s) { return '"' + s + '"'; }
inline std::string repr(const char* s) { return '"' + std::string(s) + '"'; }
inline std::string repr(std::string_view s) { return '"' + std::string(s) + '"'; }
inline std::string repr(bool b) { return b ? "true" : "false"; }
inline std::string repr(char32_t c) {
    std::ostringstream os;
    os << "U+" << std::hex << std::uppercase << static_cast<unsigned long>(c);
    return os.str();
}
inline std::string repr(char c) { return std::string("'") + c + "'"; }

#define MM_CHECK(cond)                                                        \
    do {                                                                      \
        if (!(cond)) ::mmtest::fail(__FILE__, __LINE__, "MM_CHECK failed: " #cond); \
    } while (0)

#define MM_CHECK_EQ(a, b)                                                     \
    do {                                                                      \
        const auto& _mmplus_a_ = (a);                                         \
        const auto& _mmplus_b_ = (b);                                         \
        if (!(_mmplus_a_ == _mmplus_b_)) {                                    \
            ::mmtest::fail(__FILE__, __LINE__,                                \
                           std::string("MM_CHECK_EQ failed: " #a " == " #b    \
                                       " (got " +                             \
                                       ::mmtest::repr(_mmplus_a_) + " vs " +  \
                                       ::mmtest::repr(_mmplus_b_) + ")"));    \
        }                                                                     \
    } while (0)

#define MM_CHECK_NE(a, b)                                                     \
    do {                                                                      \
        const auto& _mmplus_a_ = (a);                                         \
        const auto& _mmplus_b_ = (b);                                         \
        if (!(_mmplus_a_ != _mmplus_b_)) {                                    \
            ::mmtest::fail(__FILE__, __LINE__,                                \
                           std::string("MM_CHECK_NE failed: " #a " != " #b    \
                                       " (both were " +                       \
                                       ::mmtest::repr(_mmplus_a_) + ")"));    \
        }                                                                     \
    } while (0)

}  // namespace mmtest