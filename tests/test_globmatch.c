/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file test_globmatch.c
 * @brief Unit, POSIX class, brace alternation, validation, and ReDoS regression tests for globmatch.h.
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

static void test_character_classes_and_posix(void) {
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

    /* POSIX character classes */
    CHECK("[[:digit:]][[:digit:]]", "42", GLOBMATCH_NONE, 1);
    CHECK("[[:digit:]][[:digit:]]", "4a", GLOBMATCH_NONE, 0);
    CHECK("[[:alpha:]]*", "Hello123", GLOBMATCH_NONE, 1);
    CHECK("[[:alnum:]]", "9", GLOBMATCH_NONE, 1);
    CHECK("[[:xdigit:]][[:xdigit:]]", "fA", GLOBMATCH_NONE, 1);
    CHECK("[[:xdigit:]]", "g", GLOBMATCH_NONE, 0);
    CHECK("[[:lower:]]", "a", GLOBMATCH_NONE, 1);
    CHECK("[[:lower:]]", "A", GLOBMATCH_NONE, 0);
    CHECK("[[:lower:]]", "A", GLOBMATCH_CASEFOLD, 1);
    CHECK("[[:upper:]]", "Z", GLOBMATCH_NONE, 1);
    CHECK("[[:space:]]", "\t", GLOBMATCH_NONE, 1);
    CHECK("[[:blank:]]", " ", GLOBMATCH_NONE, 1);
    CHECK("[[:punct:]]", "!", GLOBMATCH_NONE, 1);
    CHECK("[[:print:]]", " ", GLOBMATCH_NONE, 1);
    CHECK("[[:graph:]]", " ", GLOBMATCH_NONE, 0);
    CHECK("[[:cntrl:]]", "\x07", GLOBMATCH_NONE, 1);
    CHECK("[![:digit:]]", "x", GLOBMATCH_NONE, 1);
    CHECK("[![:digit:]]", "7", GLOBMATCH_NONE, 0);
}

static void test_braces(void) {
    CHECK("*.{c,h}", "main.c", GLOBMATCH_BRACES, 1);
    CHECK("*.{c,h}", "main.h", GLOBMATCH_BRACES, 1);
    CHECK("*.{c,h}", "main.o", GLOBMATCH_BRACES, 0);
    CHECK("*.{c,h}", "main.c", GLOBMATCH_NONE, 0);
    CHECK("src/{core,cli}/**/*.{c,h}", "src/cli/main.c", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, 1);
    CHECK("src/{core,cli}/**/*.{c,h}", "src/core/sub/a.h", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, 1);
    CHECK("src/{core,cli}/**/*.{c,h}", "src/other/a.c", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, 0);
    CHECK("a{b,{c,d}}e", "ade", GLOBMATCH_BRACES, 1);
    CHECK("a{b,{c,d}}e", "abe", GLOBMATCH_BRACES, 1);
    CHECK("a{b,{c,d}}e", "afe", GLOBMATCH_BRACES, 0);
    CHECK("file{,.bak}", "file", GLOBMATCH_BRACES, 1);
    CHECK("file{,.bak}", "file.bak", GLOBMATCH_BRACES, 1);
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

static void test_validation_and_introspection(void) {
    size_t off = 99u;
    g_checks++;
    if (globmatch_validate("src/**/*.{c,h}", 14u, GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, &off) != GLOBMATCH_OK) {
        fprintf(stderr, "FAIL: valid pattern rejected\n");
        g_failures++;
    }

    g_checks++;
    if (globmatch_validate("abc[0-9", 7u, GLOBMATCH_NONE, &off) != GLOBMATCH_ERR_UNTERMINATED_CLASS || off != 3u) {
        fprintf(stderr, "FAIL: unterminated class check failed (off=%lu)\n", (unsigned long)off);
        g_failures++;
    }

    g_checks++;
    if (globmatch_validate("abc\\", 4u, GLOBMATCH_NONE, &off) != GLOBMATCH_ERR_TRAILING_ESCAPE || off != 3u) {
        fprintf(stderr, "FAIL: trailing escape check failed\n");
        g_failures++;
    }

    g_checks++;
    if (globmatch_validate("[[:bogus:]]", 11u, GLOBMATCH_NONE, &off) != GLOBMATCH_ERR_INVALID_CLASS || off != 1u) {
        fprintf(stderr, "FAIL: invalid POSIX class check failed\n");
        g_failures++;
    }

    g_checks++;
    if (globmatch_validate("[z-a]", 5u, GLOBMATCH_NONE, &off) != GLOBMATCH_ERR_INVALID_RANGE || off != 1u) {
        fprintf(stderr, "FAIL: invalid range check failed\n");
        g_failures++;
    }

    g_checks++;
    if (globmatch_validate("src/{a,b", 8u, GLOBMATCH_BRACES, &off) != GLOBMATCH_ERR_UNTERMINATED_BRACE || off != 4u) {
        fprintf(stderr, "FAIL: unbalanced brace check failed\n");
        g_failures++;
    }

    g_checks++;
    if (strcmp(globmatch_status_string(GLOBMATCH_OK), "ok") != 0) {
        fprintf(stderr, "FAIL: status string mismatch\n");
        g_failures++;
    }

    g_checks++;
    if (!globmatch_is_literal("src/main.c", 10u, GLOBMATCH_PATHNAME) ||
        globmatch_is_literal("src/*.c", 7u, GLOBMATCH_PATHNAME) ||
        globmatch_literal_prefix("src/core/*.c", 12u, GLOBMATCH_PATHNAME) != 9u ||
        globmatch_literal_prefix("src/{a,b}", 9u, GLOBMATCH_BRACES) != 4u) {
        fprintf(stderr, "FAIL: literal/prefix introspection failed\n");
        g_failures++;
    }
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
    test_character_classes_and_posix();
    test_braces();
    test_escaping_and_flags();
    test_validation_and_introspection();
    test_binary_and_null_safety();
    test_redos_linear_time();

    if (g_failures > 0) {
        fprintf(stderr, "FAILED: %d of %d checks failed.\n", g_failures, g_checks);
        return 1;
    }

    printf("PASSED: %d checks.\n", g_checks);
    return 0;
}
