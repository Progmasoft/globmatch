/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file test_globmatch.c
 * @brief Unit and ReDoS regression test suite for globmatch.h.
 */

#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stdio.h>
#include <string.h>

static int g_failures = 0;
static int g_checks = 0;

static void expect_match(const char *pattern, const char *text, unsigned int flags, int expected, int line) {
    g_checks++;
    int actual = globmatch(pattern, text, flags);
    if (actual != expected) {
        fprintf(stderr, "FAIL line %d: globmatch(\"%s\", \"%s\", 0x%x) = %d, expected %d\n",
                line, pattern, text, flags, actual, expected);
        g_failures++;
    }
}

#define CHECK(pat, txt, flags, exp) expect_match((pat), (txt), (flags), (exp), __LINE__)

static void test_basic_wildcards(void) {
    CHECK("", "", GLOBMATCH_NONE, 1);
    CHECK("", "a", GLOBMATCH_NONE, 0);
    CHECK("*", "", GLOBMATCH_NONE, 1);
    CHECK("*", "anything/at/all", GLOBMATCH_NONE, 1);
    CHECK("*.c", "main.c", GLOBMATCH_NONE, 1);
    CHECK("*.c", "main.h", GLOBMATCH_NONE, 0);
    CHECK("a?c", "abc", GLOBMATCH_NONE, 1);
    CHECK("a?c", "ac", GLOBMATCH_NONE, 0);
    CHECK("a*b*c", "axxxbyyyc", GLOBMATCH_NONE, 1);
    CHECK("a*b*c", "axxxbyyy", GLOBMATCH_NONE, 0);
    CHECK("foo***", "foo", GLOBMATCH_NONE, 1);
}

static void test_pathname_and_globstar(void) {
    CHECK("*.c", "src/main.c", GLOBMATCH_PATHNAME, 0);
    CHECK("src/*.c", "src/main.c", GLOBMATCH_PATHNAME, 1);
    CHECK("src/*.c", "src/sub/main.c", GLOBMATCH_PATHNAME, 0);
    CHECK("src/?.c", "src//.c", GLOBMATCH_PATHNAME, 0);

    CHECK("src/**/*.c", "src/main.c", GLOBMATCH_PATHNAME, 1);
    CHECK("src/**/*.c", "src/a/main.c", GLOBMATCH_PATHNAME, 1);
    CHECK("src/**/*.c", "src/a/b/c/main.c", GLOBMATCH_PATHNAME, 1);
    CHECK("src/**/*.c", "src/a/b/c/main.h", GLOBMATCH_PATHNAME, 0);
    CHECK("src/**/a.c", "src/xa.c", GLOBMATCH_PATHNAME, 0);
    CHECK("**/*.md", "README.md", GLOBMATCH_PATHNAME, 1);
    CHECK("**/*.md", "docs/guide/intro.md", GLOBMATCH_PATHNAME, 1);
    CHECK("src/**", "src/a/b/c", GLOBMATCH_PATHNAME, 1);
}

static void test_character_classes(void) {
    CHECK("[abc]", "b", GLOBMATCH_NONE, 1);
    CHECK("[abc]", "d", GLOBMATCH_NONE, 0);
    CHECK("[a-z]", "m", GLOBMATCH_NONE, 1);
    CHECK("[a-z]", "M", GLOBMATCH_NONE, 0);
    CHECK("[!a-z]", "M", GLOBMATCH_NONE, 1);
    CHECK("[^a-z]", "m", GLOBMATCH_NONE, 0);
    CHECK("[]a]", "]", GLOBMATCH_NONE, 1);
    CHECK("[]a]", "a", GLOBMATCH_NONE, 1);
    CHECK("[a-]", "-", GLOBMATCH_NONE, 1);
    CHECK("[unterminated", "[unterminated", GLOBMATCH_NONE, 1);
    CHECK("[/]", "/", GLOBMATCH_PATHNAME, 0);
    CHECK("[a-z]", "M", GLOBMATCH_CASEFOLD, 1);
}

static void test_escaping_and_flags(void) {
    CHECK("a\\*b", "a*b", GLOBMATCH_NONE, 1);
    CHECK("a\\*b", "axb", GLOBMATCH_NONE, 0);
    CHECK("a\\*b", "a\\xb", GLOBMATCH_NOESCAPE, 1);
    CHECK("a\\", "a\\", GLOBMATCH_NONE, 0);
    CHECK("a\\", "a\\", GLOBMATCH_NOESCAPE, 1);

    CHECK("*.TXT", "readme.txt", GLOBMATCH_CASEFOLD, 1);
    CHECK("*.txt", "README.TXT", GLOBMATCH_NONE, 0);

    CHECK("*", ".env", GLOBMATCH_PERIOD, 0);
    CHECK(".*", ".env", GLOBMATCH_PERIOD, 1);
    CHECK("src/*", "src/.hidden", GLOBMATCH_PATHNAME | GLOBMATCH_PERIOD, 0);
    CHECK("src/.*", "src/.hidden", GLOBMATCH_PATHNAME | GLOBMATCH_PERIOD, 1);
    CHECK("**/*.txt", ".secret/a.txt", GLOBMATCH_PATHNAME | GLOBMATCH_PERIOD, 0);
}

static void test_binary_and_null_safety(void) {
    g_checks++;
    if (globmatch(NULL, "abc", GLOBMATCH_NONE) != 0 || globmatch("abc", NULL, GLOBMATCH_NONE) != 0) {
        fprintf(stderr, "FAIL: NULL safety check failed\n");
        g_failures++;
    }

    const char pat[] = {'a', '\0', '*', 'z'};
    const char txt[] = {'a', '\0', 'x', 'y', 'z'};
    g_checks++;
    if (globmatch_n(pat, sizeof(pat), txt, sizeof(txt), GLOBMATCH_NONE) != 1) {
        fprintf(stderr, "FAIL: embedded NUL globmatch_n failed\n");
        g_failures++;
    }
}

static void test_redos_linear_time(void) {
    /* Pathological pattern that causes O(2^n) blowup in recursive backtracking matchers. */
    char pat[128];
    char txt[128];
    for (size_t i = 0; i < 60u; i++) {
        pat[2u * i] = '*';
        pat[2u * i + 1u] = 'a';
    }
    pat[120] = 'b';
    pat[121] = '\0';

    memset(txt, 'a', 120u);
    txt[120] = '\0';

    CHECK(pat, txt, GLOBMATCH_NONE, 0);
}

int main(void) {
    test_basic_wildcards();
    test_pathname_and_globstar();
    test_character_classes();
    test_escaping_and_flags();
    test_binary_and_null_safety();
    test_redos_linear_time();

    if (g_failures > 0) {
        fprintf(stderr, "FAILED: %d of %d checks failed.\n", g_failures, g_checks);
        return 1;
    }

    printf("PASSED: %d checks.\n", g_checks);
    return 0;
}
