/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file test_cpp.cpp
 * @brief Verifies strict C++17 compatibility of globmatch.h.
 */

#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <cstdio>

int main() {
    if (!globmatch("src/**/*.{c,cpp,h}", "src/engine/core.cpp", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES)) {
        std::fprintf(stderr, "FAIL: C++ brace globstar match failed\n");
        return 1;
    }
    if (globmatch_validate("src/[[:alpha:]]*.h", 18u, GLOBMATCH_PATHNAME, nullptr) != GLOBMATCH_OK) {
        std::fprintf(stderr, "FAIL: C++ validate failed\n");
        return 1;
    }
    std::puts("PASSED: C++17 compatibility checks.");
    return 0;
}
