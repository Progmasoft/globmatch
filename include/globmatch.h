/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file globmatch.h
 * @brief Zero-dependency, linear-time single-header C99/C++ glob matching library.
 *
 * Define @c GLOBMATCH_IMPLEMENTATION in exactly one C or C++ translation unit
 * before including this header:
 *
 * @code{.c}
 * #define GLOBMATCH_IMPLEMENTATION
 * #include "globmatch.h"
 * @endcode
 *
 * Supported syntax:
 * - @c *          Matches zero or more characters (excluding @c '/' when @ref GLOBMATCH_PATHNAME is set).
 * - @c **         Globstar; matches zero or more characters across path separators.
 *                 When written as @c **\/ at a path boundary under @ref GLOBMATCH_PATHNAME,
 *                 matches zero or more whole directory segments.
 * - @c ?          Matches any single character (excluding @c '/' when @ref GLOBMATCH_PATHNAME is set).
 * - @c [abc]      Character class supporting ranges (@c [a-z]), negation (@c [!a-z] or @c [^a-z]),
 *                 and ASCII POSIX classes (@c [:alpha:], @c [:digit:], @c [:alnum:], @c [:lower:],
 *                 @c [:upper:], @c [:xdigit:], @c [:space:], @c [:blank:], @c [:punct:],
 *                 @c [:print:], @c [:graph:], @c [:cntrl:]).
 * - @c {a,b,c}    Brace alternation when @ref GLOBMATCH_BRACES is set (bounded depth and branch budget).
 * - @c \x         Escapes the next character literally (unless @ref GLOBMATCH_NOESCAPE is set).
 *
 * Performance & safety:
 * - Iterative checkpoint core: no recursion, no heap allocations in standard matching,
 *   immune to exponential backtracking (ReDoS).
 */

#ifndef GLOBMATCH_H
#define GLOBMATCH_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Library version string. */
#define GLOBMATCH_VERSION "0.2.0"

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

/** Enable bounded @c {a,b} brace alternation. */
#define GLOBMATCH_BRACES    (1u << 4)

/** Maximum nested brace expansion depth when @ref GLOBMATCH_BRACES is enabled. */
#define GLOBMATCH_MAX_BRACE_DEPTH    8u

/** Maximum total brace expansion branches evaluated per call to prevent combinatorial blowup. */
#define GLOBMATCH_MAX_BRACE_BRANCHES 1024u

/** Pattern validation status returned by @ref globmatch_validate. */
typedef enum {
    GLOBMATCH_OK = 0,
    GLOBMATCH_ERR_NULL,
    GLOBMATCH_ERR_UNTERMINATED_CLASS,
    GLOBMATCH_ERR_TRAILING_ESCAPE,
    GLOBMATCH_ERR_INVALID_CLASS,
    GLOBMATCH_ERR_INVALID_RANGE,
    GLOBMATCH_ERR_UNTERMINATED_BRACE
} GlobmatchStatus;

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
 * Safe for buffers containing embedded NUL bytes; performs zero heap allocations
 * for standard matching (and for @ref GLOBMATCH_BRACES patterns up to 2048 bytes).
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

/**
 * @brief Validate a glob pattern's syntax without executing a match.
 *
 * @param pattern      Glob pattern bytes.
 * @param pattern_len  Byte length of @p pattern.
 * @param flags        Bitwise OR of @c GLOBMATCH_* flags.
 * @param error_offset Optional output pointer receiving the 0-based byte offset of the first error.
 * @return @ref GLOBMATCH_OK if valid, or a specific @ref GlobmatchStatus error code.
 */
GlobmatchStatus globmatch_validate(const char *pattern, size_t pattern_len,
                                   unsigned int flags, size_t *error_offset);

/**
 * @brief Return a human-readable ASCII message for a @ref GlobmatchStatus code.
 */
const char *globmatch_status_string(GlobmatchStatus status);

/**
 * @brief Return @c 1 if @p pattern contains no unescaped wildcard metacharacters, @c 0 otherwise.
 */
int globmatch_is_literal(const char *pattern, size_t pattern_len, unsigned int flags);

/**
 * @brief Return the byte length of the literal (non-wildcard) prefix of @p pattern.
 *
 * Useful for directory walkers that want to skip scanning subtrees outside a pattern's fixed prefix.
 */
size_t globmatch_literal_prefix(const char *pattern, size_t pattern_len, unsigned int flags);

#ifdef __cplusplus
}
#endif

#ifdef GLOBMATCH_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>

static unsigned char gm_fold_ascii(unsigned char c, unsigned int flags) {
    if ((flags & GLOBMATCH_CASEFOLD) != 0u && c >= (unsigned char)'A' && c <= (unsigned char)'Z') {
        return (unsigned char)(c + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return c;
}

static int gm_is_hidden_dot(const char *text, size_t pos, unsigned int flags) {
    if ((flags & GLOBMATCH_PERIOD) == 0u || text[pos] != '.') {
        return 0;
    }
    if (pos == 0u) {
        return 1;
    }
    return (flags & GLOBMATCH_PATHNAME) != 0u && text[pos - 1u] == '/';
}

static int gm_match_posix_class(const char *name, size_t name_len, unsigned char c, unsigned int flags) {
    int is_upper = (c >= (unsigned char)'A' && c <= (unsigned char)'Z');
    int is_lower = (c >= (unsigned char)'a' && c <= (unsigned char)'z');
    int is_alpha = is_upper || is_lower;
    int is_digit = (c >= (unsigned char)'0' && c <= (unsigned char)'9');

    if (name_len == 5u && memcmp(name, "alnum", 5u) == 0) {
        return is_alpha || is_digit;
    }
    if (name_len == 5u && memcmp(name, "alpha", 5u) == 0) {
        return is_alpha;
    }
    if (name_len == 5u && memcmp(name, "blank", 5u) == 0) {
        return c == (unsigned char)' ' || c == (unsigned char)'\t';
    }
    if (name_len == 5u && memcmp(name, "cntrl", 5u) == 0) {
        return c < 0x20u || c == 0x7Fu;
    }
    if (name_len == 5u && memcmp(name, "digit", 5u) == 0) {
        return is_digit;
    }
    if (name_len == 5u && memcmp(name, "graph", 5u) == 0) {
        return c >= 0x21u && c <= 0x7Eu;
    }
    if (name_len == 5u && memcmp(name, "lower", 5u) == 0) {
        return (flags & GLOBMATCH_CASEFOLD) != 0u ? is_alpha : is_lower;
    }
    if (name_len == 5u && memcmp(name, "print", 5u) == 0) {
        return c >= 0x20u && c <= 0x7Eu;
    }
    if (name_len == 5u && memcmp(name, "punct", 5u) == 0) {
        return (c >= 0x21u && c <= 0x7Eu) && !is_alpha && !is_digit;
    }
    if (name_len == 5u && memcmp(name, "space", 5u) == 0) {
        return c == (unsigned char)' ' || (c >= (unsigned char)'\t' && c <= (unsigned char)'\r');
    }
    if (name_len == 5u && memcmp(name, "upper", 5u) == 0) {
        return (flags & GLOBMATCH_CASEFOLD) != 0u ? is_alpha : is_upper;
    }
    if (name_len == 6u && memcmp(name, "xdigit", 6u) == 0) {
        return is_digit ||
               (c >= (unsigned char)'a' && c <= (unsigned char)'f') ||
               (c >= (unsigned char)'A' && c <= (unsigned char)'F');
    }
    return -1;
}

static int gm_is_known_posix_class(const char *name, size_t name_len) {
    return gm_match_posix_class(name, name_len, (unsigned char)'a', 0u) >= 0;
}

/**
 * Match a bracket expression starting at @p pattern[*p_idx] == '[' against @p ch.
 * Returns -1 on unterminated '[', 1 on match, 0 on no match.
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

        if (pattern[i] == '[' && i + 1u < pattern_len && pattern[i + 1u] == ':') {
            size_t close = i + 2u;
            while (close + 1u < pattern_len && !(pattern[close] == ':' && pattern[close + 1u] == ']')) {
                close++;
            }
            if (close + 1u < pattern_len && pattern[close] == ':' && pattern[close + 1u] == ']') {
                int pm = gm_match_posix_class(pattern + i + 2u, close - (i + 2u), ch, flags);
                if (pm == 1) {
                    matched = 1;
                }
                i = close + 2u;
                continue;
            }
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
        } else if (target == gm_fold_ascii(c1, flags)) {
            matched = 1;
        }
    }

    return -1; /* unterminated '[' */
}

static int gm_match_core(const char *pattern, size_t pattern_len,
                         const char *text, size_t text_len,
                         unsigned int flags) {
    const size_t none = (size_t)-1;
    const int pathname = (flags & GLOBMATCH_PATHNAME) != 0u;
    const int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;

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
            if (p - run_start >= 2u) {
                int at_boundary = (run_start == 0u || pattern[run_start - 1u] == '/');
                if (pathname && at_boundary && p < pattern_len && pattern[p] == '/') {
                    p++;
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

    while (p < pattern_len && pattern[p] == '*') {
        p++;
    }

    return p == pattern_len ? 1 : 0;
}

static int gm_find_brace_group(const char *pattern, size_t pattern_len, unsigned int flags,
                               size_t *out_open, size_t *out_close) {
    int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;
    int in_class = 0;

    for (size_t i = 0u; i < pattern_len; i++) {
        char c = pattern[i];
        if (c == '\\' && !noescape && i + 1u < pattern_len) {
            i++;
            continue;
        }
        if (in_class) {
            if (c == ']') {
                in_class = 0;
            }
            continue;
        }
        if (c == '[') {
            in_class = 1;
            continue;
        }
        if (c == '{') {
            unsigned int depth = 1u;
            int has_comma = 0;
            for (size_t j = i + 1u; j < pattern_len; j++) {
                char cj = pattern[j];
                if (cj == '\\' && !noescape && j + 1u < pattern_len) {
                    j++;
                    continue;
                }
                if (cj == '{') {
                    depth++;
                } else if (cj == '}') {
                    depth--;
                    if (depth == 0u) {
                        if (has_comma) {
                            *out_open = i;
                            *out_close = j;
                            return 1;
                        }
                        break;
                    }
                } else if (cj == ',' && depth == 1u) {
                    has_comma = 1;
                }
            }
        }
    }
    return 0;
}

static int gm_match_braces(const char *pattern, size_t pattern_len,
                           const char *text, size_t text_len,
                           unsigned int flags, unsigned int depth, unsigned int *budget) {
    size_t open = 0u;
    size_t close = 0u;
    if (depth >= GLOBMATCH_MAX_BRACE_DEPTH ||
        !gm_find_brace_group(pattern, pattern_len, flags, &open, &close)) {
        return gm_match_core(pattern, pattern_len, text, text_len, flags);
    }

    int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;
    size_t prefix_len = open;
    size_t suffix_start = close + 1u;
    size_t suffix_len = pattern_len - suffix_start;

    size_t alt_start = open + 1u;
    unsigned int nested = 0u;
    for (size_t i = open + 1u; i <= close; i++) {
        int at_split = 0;
        if (i == close) {
            at_split = 1;
        } else {
            char c = pattern[i];
            if (c == '\\' && !noescape && i + 1u < close) {
                i++;
                continue;
            }
            if (c == '{') {
                nested++;
            } else if (c == '}') {
                if (nested > 0u) {
                    nested--;
                }
            } else if (c == ',' && nested == 0u) {
                at_split = 1;
            }
        }

        if (at_split) {
            if (*budget == 0u) {
                return 0;
            }
            (*budget)--;

            size_t alt_len = i - alt_start;
            size_t total = prefix_len + alt_len + suffix_len;
            char stack_buf[2048];
            char *buf = stack_buf;
            int heap = 0;
            if (total > sizeof(stack_buf)) {
                buf = (char *)malloc(total);
                if (buf == NULL) {
                    return 0;
                }
                heap = 1;
            }

            if (prefix_len > 0u) {
                memcpy(buf, pattern, prefix_len);
            }
            if (alt_len > 0u) {
                memcpy(buf + prefix_len, pattern + alt_start, alt_len);
            }
            if (suffix_len > 0u) {
                memcpy(buf + prefix_len + alt_len, pattern + suffix_start, suffix_len);
            }

            int matched = gm_match_braces(buf, total, text, text_len, flags, depth + 1u, budget);
            if (heap) {
                free(buf);
            }
            if (matched) {
                return 1;
            }
            alt_start = i + 1u;
        }
    }

    return 0;
}

int globmatch_n(const char *pattern, size_t pattern_len,
                const char *text, size_t text_len,
                unsigned int flags) {
    if ((pattern == NULL && pattern_len > 0u) || (text == NULL && text_len > 0u)) {
        return 0;
    }

    if ((flags & GLOBMATCH_BRACES) != 0u) {
        unsigned int budget = GLOBMATCH_MAX_BRACE_BRANCHES;
        return gm_match_braces(pattern, pattern_len, text, text_len, flags, 0u, &budget);
    }

    return gm_match_core(pattern, pattern_len, text, text_len, flags);
}

int globmatch(const char *pattern, const char *text, unsigned int flags) {
    if (pattern == NULL || text == NULL) {
        return 0;
    }
    return globmatch_n(pattern, strlen(pattern), text, strlen(text), flags);
}

static GlobmatchStatus gm_validate_class(const char *pattern, size_t pattern_len,
                                         size_t *p_idx, unsigned int flags, size_t *error_offset) {
    size_t open_pos = *p_idx;
    size_t i = open_pos + 1u;
    int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;

    if (i < pattern_len && (pattern[i] == '!' || pattern[i] == '^')) {
        i++;
    }
    if (i >= pattern_len) {
        if (error_offset != NULL) {
            *error_offset = open_pos;
        }
        return GLOBMATCH_ERR_UNTERMINATED_CLASS;
    }

    size_t start = i;
    while (i < pattern_len) {
        if (pattern[i] == ']' && i > start) {
            *p_idx = i + 1u;
            return GLOBMATCH_OK;
        }

        if (pattern[i] == '[' && i + 1u < pattern_len && pattern[i + 1u] == ':') {
            size_t close = i + 2u;
            while (close + 1u < pattern_len && !(pattern[close] == ':' && pattern[close + 1u] == ']')) {
                close++;
            }
            if (close + 1u >= pattern_len) {
                if (error_offset != NULL) {
                    *error_offset = i;
                }
                return GLOBMATCH_ERR_UNTERMINATED_CLASS;
            }
            if (!gm_is_known_posix_class(pattern + i + 2u, close - (i + 2u))) {
                if (error_offset != NULL) {
                    *error_offset = i;
                }
                return GLOBMATCH_ERR_INVALID_CLASS;
            }
            i = close + 2u;
            continue;
        }

        unsigned char c1 = (unsigned char)pattern[i];
        size_t elem_pos = i;
        if (c1 == '\\' && !noescape) {
            if (i + 1u >= pattern_len) {
                if (error_offset != NULL) {
                    *error_offset = i;
                }
                return GLOBMATCH_ERR_TRAILING_ESCAPE;
            }
            i++;
            c1 = (unsigned char)pattern[i];
        }
        i++;

        if (i + 1u < pattern_len && pattern[i] == '-' && pattern[i + 1u] != ']') {
            i++;
            unsigned char c2 = (unsigned char)pattern[i];
            if (c2 == '\\' && !noescape) {
                if (i + 1u >= pattern_len) {
                    if (error_offset != NULL) {
                        *error_offset = i;
                    }
                    return GLOBMATCH_ERR_TRAILING_ESCAPE;
                }
                i++;
                c2 = (unsigned char)pattern[i];
            }
            i++;
            if (gm_fold_ascii(c1, flags) > gm_fold_ascii(c2, flags)) {
                if (error_offset != NULL) {
                    *error_offset = elem_pos;
                }
                return GLOBMATCH_ERR_INVALID_RANGE;
            }
        }
    }

    if (error_offset != NULL) {
        *error_offset = open_pos;
    }
    return GLOBMATCH_ERR_UNTERMINATED_CLASS;
}

GlobmatchStatus globmatch_validate(const char *pattern, size_t pattern_len,
                                   unsigned int flags, size_t *error_offset) {
    if (error_offset != NULL) {
        *error_offset = 0u;
    }
    if (pattern == NULL && pattern_len > 0u) {
        return GLOBMATCH_ERR_NULL;
    }

    int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;
    int braces = (flags & GLOBMATCH_BRACES) != 0u;
    unsigned int brace_depth = 0u;
    size_t last_open_brace = 0u;

    size_t i = 0u;
    while (i < pattern_len) {
        char c = pattern[i];
        if (c == '\\' && !noescape) {
            if (i + 1u >= pattern_len) {
                if (error_offset != NULL) {
                    *error_offset = i;
                }
                return GLOBMATCH_ERR_TRAILING_ESCAPE;
            }
            i += 2u;
            continue;
        }
        if (c == '[') {
            GlobmatchStatus st = gm_validate_class(pattern, pattern_len, &i, flags, error_offset);
            if (st != GLOBMATCH_OK) {
                return st;
            }
            continue;
        }
        if (braces && c == '{') {
            if (brace_depth == 0u) {
                last_open_brace = i;
            }
            brace_depth++;
        } else if (braces && c == '}') {
            if (brace_depth == 0u) {
                if (error_offset != NULL) {
                    *error_offset = i;
                }
                return GLOBMATCH_ERR_UNTERMINATED_BRACE;
            }
            brace_depth--;
        }
        i++;
    }

    if (braces && brace_depth > 0u) {
        if (error_offset != NULL) {
            *error_offset = last_open_brace;
        }
        return GLOBMATCH_ERR_UNTERMINATED_BRACE;
    }

    return GLOBMATCH_OK;
}

const char *globmatch_status_string(GlobmatchStatus status) {
    switch (status) {
        case GLOBMATCH_OK:                     return "ok";
        case GLOBMATCH_ERR_NULL:               return "null pattern pointer";
        case GLOBMATCH_ERR_UNTERMINATED_CLASS: return "unterminated character class '['";
        case GLOBMATCH_ERR_TRAILING_ESCAPE:    return "trailing backslash escape";
        case GLOBMATCH_ERR_INVALID_CLASS:      return "unknown POSIX character class";
        case GLOBMATCH_ERR_INVALID_RANGE:      return "inverted character range in class";
        case GLOBMATCH_ERR_UNTERMINATED_BRACE: return "unbalanced brace expression '{...}'";
        default:                               return "unknown error";
    }
}

size_t globmatch_literal_prefix(const char *pattern, size_t pattern_len, unsigned int flags) {
    if (pattern == NULL) {
        return 0u;
    }

    int noescape = (flags & GLOBMATCH_NOESCAPE) != 0u;
    int braces = (flags & GLOBMATCH_BRACES) != 0u;

    for (size_t i = 0u; i < pattern_len; i++) {
        char c = pattern[i];
        if (c == '\\' && !noescape) {
            return i;
        }
        if (c == '*' || c == '?' || c == '[' || (braces && (c == '{' || c == '}'))) {
            return i;
        }
    }

    return pattern_len;
}

int globmatch_is_literal(const char *pattern, size_t pattern_len, unsigned int flags) {
    if (pattern == NULL && pattern_len > 0u) {
        return 0;
    }
    return globmatch_literal_prefix(pattern, pattern_len, flags) == pattern_len ? 1 : 0;
}

#endif /* GLOBMATCH_IMPLEMENTATION */

#endif /* GLOBMATCH_H */
