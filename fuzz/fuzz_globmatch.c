/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file fuzz_globmatch.c
 * @brief libFuzzer harness for globmatch_n.
 */

#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stddef.h>
#include <stdint.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2u) {
        return 0;
    }

    unsigned int flags = (unsigned int)(data[0] & 0x0Fu);
    size_t split = (size_t)data[1] % (size - 1u);
    const char *pattern = (const char *)(data + 2u);
    size_t pattern_len = split;
    const char *text = (const char *)(data + 2u + split);
    size_t text_len = (size - 2u) - split;

    (void)globmatch_n(pattern, pattern_len, text, text_len, flags);
    return 0;
}
