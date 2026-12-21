#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <iostream>
#include <string>

inline void check(bool condition, const std::string& description, int& failures) {
    if (condition) {
        std::cout << "[PASS] " << description << '\n';
    } else {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    }
}

inline int summarize_tests(const std::string& suite_name, int failures) {
    if (failures == 0) {
        std::cout << suite_name << ": all checks passed.\n";
        return 0;
    }
    std::cerr << suite_name << ": " << failures << " check(s) failed.\n";
    return 1;
}

#endif
