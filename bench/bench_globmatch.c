/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file bench_globmatch.c
 * @brief Microbenchmark for globmatch.h across typical, globstar, POSIX, brace, and ReDoS workloads.
 */

#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static void run_bench(const char *label, const char *pat, const char *txt,
                      unsigned int flags, unsigned long iterations) {
    size_t plen = strlen(pat);
    size_t tlen = strlen(txt);
    volatile int sink = 0;

    clock_t start = clock();
    for (unsigned long i = 0; i < iterations; i++) {
        sink += globmatch_n(pat, plen, txt, tlen, flags);
    }
    clock_t end = clock();

    double secs = (double)(end - start) / (double)CLOCKS_PER_SEC;
    double ns_per_op = (secs * 1e9) / (double)iterations;
    printf("%-28s %8lu iters  %7.1f ns/op  (sink=%d)\n", label, iterations, ns_per_op, sink);
}

int main(void) {
    char redos_pat[128];
    char redos_txt[128];
    for (size_t i = 0; i < 40u; i++) {
        redos_pat[2u * i] = '*';
        redos_pat[2u * i + 1u] = 'a';
    }
    redos_pat[80] = 'b';
    redos_pat[81] = '\0';
    memset(redos_txt, 'a', 80u);
    redos_txt[80] = '\0';

    printf("globmatch %s microbenchmark\n", GLOBMATCH_VERSION);
    printf("----------------------------------------------------------------\n");
    run_bench("simple *.c", "*.c", "parser_lexer.c", GLOBMATCH_PATHNAME, 2000000UL);
    run_bench("globstar src/**/*.c", "src/**/*.c", "src/a/b/c/d/parser.c", GLOBMATCH_PATHNAME, 1000000UL);
    run_bench("POSIX [[:xdigit:]]", "*-[[:xdigit:]][[:xdigit:]][[:xdigit:]][[:xdigit:]].log", "build-9fA2.log", GLOBMATCH_NONE, 1000000UL);
    run_bench("braces {c,h,cpp}", "src/**/*.{c,h,cpp}", "src/engine/render.cpp", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, 500000UL);
    run_bench("ReDoS 40x '*a' + 'b'", redos_pat, redos_txt, GLOBMATCH_NONE, 100000UL);
    return 0;
}
