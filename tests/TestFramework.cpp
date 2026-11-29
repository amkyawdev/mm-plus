#include "tests/TestFramework.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace mmtest {

std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

Registrar::Registrar(const std::string& name, std::function<void()> fn) {
    registry().push_back(TestCase{name, std::move(fn)});
}

void fail(const char* file, int line, const std::string& message) {
    throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + message);
}

int runAll() {
    int passed = 0;
    int failed = 0;
    for (const TestCase& tc : registry()) {
        try {
            tc.fn();
            ++passed;
            std::cout << "[PASS] " << tc.name << '\n';
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[FAIL] " << tc.name << '\n'
                      << "       " << e.what() << '\n';
        } catch (...) {
            ++failed;
            std::cout << "[FAIL] " << tc.name << ": unknown exception\n";
        }
    }
    std::cout << '\n' << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace mmtest

int main() {
    return mmtest::runAll();
}