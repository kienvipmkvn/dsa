// Minimal assertion helper so each C++ test file compiles standalone with no test
// framework: build one .test.cpp, run it, non-zero exit means a failure.
#pragma once

#include <iostream>
#include <string>
#include <vector>

namespace check {

inline int passed = 0;
inline int failed = 0;
inline int skipped = 0;

template <typename T>
inline void show(std::ostream &os, const T &value) {
    os << value;
}

template <typename T>
inline void show(std::ostream &os, const std::vector<T> &values) {
    os << "[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) os << ",";
        show(os, values[i]);
    }
    os << "]";
}

inline void is_true(const std::string &label, bool condition) {
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cout << "  FAIL  " << label << " -- expected true\n";
    }
}

template <typename T, typename U>
inline void equal(const std::string &label, const T &actual, const U &expected) {
    if (actual == expected) {
        ++passed;
        return;
    }
    ++failed;
    std::cout << "  FAIL  " << label << "\n        expected: ";
    show(std::cout, expected);
    std::cout << "\n        actual:   ";
    show(std::cout, actual);
    std::cout << "\n";
}

inline void skip(const std::string &label) {
    ++skipped;
    std::cout << "  SKIP  " << label << "\n";
}

/// Prints the tally and returns the process exit code.
inline int report() {
    std::cout << passed << " passed, " << failed << " failed, " << skipped << " skipped\n";
    return failed == 0 ? 0 : 1;
}

} // namespace check
