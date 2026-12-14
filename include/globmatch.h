/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file globmatch.h
 * @brief Zero-dependency, linear-time single-header C99 glob matching library.
 *
 * Define @c GLOBMATCH_IMPLEMENTATION in exactly one C/C++ translation unit
 * before including this header:
 *
 * @code{.c}
 * #define GLOBMATCH_IMPLEMENTATION
 * #include "globmatch.h"
 * @endcode
 *
 * Supported syntax:
 * - @c *       Matches zero or more characters (excluding @c '/' when @ref GLOBMATCH_PATHNAME is set).
 * - @c **      Globstar; matches zero or more characters across path separators.
 *              When written as @c **\/ at a path boundary under @ref GLOBMATCH_PATHNAME,
 *              matches zero or more whole directory segments.
 * - @c ?       Matches any single character (excluding @c '/' when @ref GLOBMATCH_PATHNAME is set).
 * - @c [abc]   Character class supporting ranges (@c [a-z]) and negation (@c [!a-z] or @c [^a-z]).
 * - @c \x      Escapes the next character literally (unless @ref GLOBMATCH_NOESCAPE is set).
 *
 * Performance & safety:
 * - Iterative checkpoint algorithm: no recursion, no heap allocations, immune to
 *   exponential backtracking (ReDoS).
 */

#ifndef GLOBMATCH_H
#define GLOBMATCH_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Library version string. */
#define GLOBMATCH_VERSION "0.1.0"

/** Default matching mode: @c '/' has no special meaning, backslash escapes are enabled. */
#define GLOBMATCH_NONE      0u

/** Treat @c '/' as a path separator: @c '*' and @c '?' do not match @c '/'. */
#define GLOBMATCH_PATHNAME  (1u << 0)

/** Disable backslash (@c '\') escaping; treat @c '\' as an ordinary character. */
#define GLOBMATCH_NOESCAPE  (1u << 1)

/** Require a leading @c '.' (at start of string, or after @c '/' with @ref GLOBMATCH_PATHNAME) to match explicitly. */
#define GLOBMATCH_PERIOD    (1u << 2)

/** Match ASCII letters case-insensitively. */
#define GLOBMATCH_CASEFOLD  (1u << 3)

/**
 * @brief Match a NUL-terminated string @p text against a NUL-terminated glob @p pattern.
 *
 * @param pattern Glob pattern (must not be NULL).
 * @param text    Input string (must not be NULL).
 * @param flags   Bitwise OR of @c GLOBMATCH_* flags.
 * @return @c 1 if @p text matches @p pattern, @c 0 otherwise.
 */
int globmatch(const char *pattern, const char *text, unsigned int flags);

/**
 * @brief Match a length-delimited string @p text against a length-delimited glob @p pattern.
 *
 * Safe for buffers containing embedded NUL bytes; performs zero heap allocations.
 *
 * @param pattern     Glob pattern bytes (may be NULL only when @p pattern_len is 0).
 * @param pattern_len Byte length of @p pattern.
 * @param text        Input bytes (may be NULL only when @p text_len is 0).
 * @param text_len    Byte length of @p text.
 * @param flags       Bitwise OR of @c GLOBMATCH_* flags.
 * @return @c 1 if @p text matches @p pattern, @c 0 otherwise.
 */
int globmatch_n(const char *pattern, size_t pattern_len,
                const char *text, size_t text_len,
                unsigned int flags);

#ifdef __cplusplus
}
#endif

#ifdef GLOBMATCH_IMPLEMENTATION

#include <string.h>

static unsigned char gm_fold_ascii(unsigned char c, unsigned int flags) {
    if ((flags & GLOBMATCH_CASEFOLD) != 0u && c >= (unsigned char)'A' && c <= (unsigned char)'Z') {
        return (unsigned char)(c + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return c;
}

static int gm_is_hidden_dot(const char *text, size_t pos, unsigned int flags) {
    if ((flags & GLOBMATCH_PERIOD) == 0u) {
        return 0;
    }
    if (text[pos] != '.') {
        return 0;
    }
    if (pos == 0u) {
        return 1;
    }
    return (flags & GLOBMATCH_PATHNAME) != 0u && text[pos - 1u] == '/';
}

/**
 * Match a bracket expression starting at @p pattern[*p_idx] == '[' against @p ch.
 * On malformed/unterminated '[', returns -1 so the caller treats '[' as a literal.
 * On valid bracket expression, advances *p_idx past the closing ']' and returns 1 (match) or 0 (no match).
 */
static int gm_match_class(const char *pattern, size_t pattern_len, size_t *p_idx,
                          unsigned char ch, unsigned int flags) {
    size_t i = *p_idx + 1u;
    int negate = 0;
    int matched = 0;
    unsigned char target = gm_fold_ascii(ch, flags);

    if (i >= pattern_len) {
        return -1;
    }
    if (pattern[i] == '!' || pattern[i] == '^') {
        negate = 1;
        i++;
    }
    if (i >= pattern_len) {
        return -1;
    }

    size_t start = i;
    while (i < pattern_len) {
        if (pattern[i] == ']' && i > start) {
            *p_idx = i + 1u;
            return negate ? !matched : matched;
        }

        unsigned char c1 = (unsigned char)pattern[i];
        if (c1 == '\\' && (flags & GLOBMATCH_NOESCAPE) == 0u && i + 1u < pattern_len) {
            i++;
            c1 = (unsigned char)pattern[i];
        }
        i++;

        if (i + 1u < pattern_len && pattern[i] == '-' && pattern[i + 1u] != ']') {
            i++; /* skip '-' */
            unsigned char c2 = (unsigned char)pattern[i];
            if (c2 == '\\' && (flags & GLOBMATCH_NOESCAPE) == 0u && i + 1u < pattern_len) {
                i++;
                c2 = (unsigned char)pattern[i];
            }
            i++;

            unsigned char lo = gm_fold_ascii(c1, flags);
            unsigned char hi = gm_fold_ascii(c2, flags);
            if (lo <= hi && target >= lo && target <= hi) {
                matched = 1;
            }
        } else {
            if (target == gm_fold_ascii(c1, flags)) {
                matched = 1;
            }
        }
    }

    return -1; /* unterminated '[' */
}

int globmatch_n(const char *pattern, size_t pattern_len,
                const char *text, size_t text_len,
                unsigned int flags) {
    const size_t none = (size_t)-1;
    const int pathname = (flags & GLOBMATCH_PATHNAME) != 0u;
    const int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;

    if ((pattern == NULL && pattern_len > 0u) || (text == NULL && text_len > 0u)) {
        return 0;
    }

    size_t p = 0u;
    size_t t = 0u;
    size_t star_p = none;
    size_t star_t = 0u;
    size_t gstar_p = none;
    size_t gstar_t = 0u;
    int gstar_dir_boundary = 0;

    while (t < text_len) {
        if (p < pattern_len && pattern[p] == '*') {
            size_t run_start = p;
            while (p < pattern_len && pattern[p] == '*') {
                p++;
            }
            size_t run_len = p - run_start;
            int is_globstar = (run_len >= 2u);

            if (is_globstar) {
                int at_boundary = (run_start == 0u || pattern[run_start - 1u] == '/');
                if (pathname && at_boundary && p < pattern_len && pattern[p] == '/') {
                    p++; /* try matching zero directories first */
                    gstar_p = p;
                    gstar_t = t;
                    gstar_dir_boundary = 1;
                } else {
                    gstar_p = p;
                    gstar_t = t;
                    gstar_dir_boundary = 0;
                }
                star_p = none;
            } else {
                star_p = p;
                star_t = t;
            }
            continue;
        }

        if (p < pattern_len && pattern[p] == '?') {
            if ((!pathname || text[t] != '/') && !gm_is_hidden_dot(text, t, flags)) {
                p++;
                t++;
                continue;
            }
        } else if (p < pattern_len && pattern[p] == '[') {
            if ((!pathname || text[t] != '/') && !gm_is_hidden_dot(text, t, flags)) {
                size_t next_p = p;
                int cls = gm_match_class(pattern, pattern_len, &next_p, (unsigned char)text[t], flags);
                if (cls == 1) {
                    p = next_p;
                    t++;
                    continue;
                }
                if (cls == -1 && text[t] == '[') {
                    p++;
                    t++;
                    continue;
                }
            }
        } else if (p < pattern_len) {
            size_t lit_p = p;
            unsigned char pc = (unsigned char)pattern[lit_p];
            if (pc == '\\' && !noescape) {
                if (lit_p + 1u < pattern_len) {
                    lit_p++;
                    pc = (unsigned char)pattern[lit_p];
                } else {
                    /* Trailing lone backslash cannot match cleanly. */
                    goto backtrack;
                }
            }
            if (gm_fold_ascii(pc, flags) == gm_fold_ascii((unsigned char)text[t], flags)) {
                p = lit_p + 1u;
                t++;
                continue;
            }
        }

backtrack:
        if (star_p != none && star_t < text_len &&
            (!pathname || text[star_t] != '/') &&
            !gm_is_hidden_dot(text, star_t, flags)) {
            star_t++;
            t = star_t;
            p = star_p;
            continue;
        }

        if (gstar_p != none && gstar_t < text_len) {
            if (gstar_dir_boundary) {
                if (gm_is_hidden_dot(text, gstar_t, flags)) {
                    gstar_p = none;
                    return 0;
                }
                size_t scan = gstar_t;
                while (scan < text_len && text[scan] != '/') {
                    scan++;
                }
                if (scan < text_len) {
                    gstar_t = scan + 1u;
                    t = gstar_t;
                    p = gstar_p;
                    star_p = none;
                    continue;
                }
                gstar_p = none;
                return 0;
            }

            if (gm_is_hidden_dot(text, gstar_t, flags)) {
                gstar_p = none;
                return 0;
            }
            gstar_t++;
            t = gstar_t;
            p = gstar_p;
            star_p = none;
            continue;
        }

        return 0;
    }

    /* Consume trailing wildcards (and trailing empty globstar directory segments). */
    while (p < pattern_len) {
        if (pattern[p] == '*') {
            p++;
            continue;
        }
        break;
    }

    return p == pattern_len ? 1 : 0;
}

int globmatch(const char *pattern, const char *text, unsigned int flags) {
    if (pattern == NULL || text == NULL) {
        return 0;
    }
    return globmatch_n(pattern, strlen(pattern), text, strlen(text), flags);
}

#endif /* GLOBMATCH_IMPLEMENTATION */

#endif /* GLOBMATCH_H */
