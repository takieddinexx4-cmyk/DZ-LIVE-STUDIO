// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdio>
#include <string>

namespace dz::test {
inline int& failures() { static int n = 0; return n; }
inline int& checks() { static int n = 0; return n; }
inline void report(bool ok, const char* expr, const char* file, int line) {
    ++checks();
    if (!ok) {
        ++failures();
        std::printf("FAIL %s:%d: %s\n", file, line, expr);
    }
}
inline void reportEqStr(const std::string& a, const std::string& b, const char* expr,
                        const char* file, int line) {
    ++checks();
    if (a != b) {
        ++failures();
        std::printf("FAIL %s:%d: %s\n  left : %s\n  right: %s\n", file, line, expr,
                    a.c_str(), b.c_str());
    }
}
} // namespace dz::test

#define CHECK(cond) ::dz::test::report(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
#define CHECK_EQ_STR(a, b) ::dz::test::reportEqStr((a), (b), #a " == " #b, __FILE__, __LINE__)
#define CHECK_CONTAINS(hay, needle) \
    ::dz::test::report((hay).find(needle) != std::string::npos, \
                       #hay " contains " #needle, __FILE__, __LINE__)
#define CHECK_NOT_CONTAINS(hay, needle) \
    ::dz::test::report((hay).find(needle) == std::string::npos, \
                       #hay " must not contain " #needle, __FILE__, __LINE__)
