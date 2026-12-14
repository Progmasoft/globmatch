/* SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0 */
/**
 * @file main.c
 * @brief Command-line interface for globmatch.
 */

#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    CMD_MATCH = 0,
    CMD_CHECK,
    CMD_HELP,
    CMD_VERSION
} CliAction;

typedef struct {
    CliAction action;
    unsigned int flags;
    int quiet;
    int invert;
    int count_only;
    int nul_delim;
    const char *pattern;
    int first_path_idx;
    int argc;
    char **argv;
} CliOptions;

static void print_help(FILE *out) {
    fprintf(out,
            "globmatch %s - linear-time glob matching CLI (PMP-NRL 1.0)\n"
            "\n"
            "Usage:\n"
            "  globmatch [options] <pattern> [paths...]\n"
            "  globmatch --check [options] <pattern>\n"
            "\n"
            "When no paths are given on the command line, candidate entries are read from stdin.\n"
            "\n"
            "Options:\n"
            "  -p, --pathname   Treat '/' as a path separator\n"
            "  -i, --casefold   Match ASCII letters case-insensitively\n"
            "  -e, --noescape   Disable backslash escaping\n"
            "  -d, --period     Require leading '.' to be matched explicitly\n"
            "  -b, --braces     Enable bounded {a,b} brace alternation\n"
            "  -v, --invert     Select non-matching paths\n"
            "  -c, --count      Print only the number of matching paths\n"
            "  -0, --null       Use NUL bytes instead of newlines for stdin/stdout\n"
            "  -q, --quiet      Suppress output; communicate via exit status only\n"
            "      --check      Validate pattern syntax and exit (0 = valid, 2 = invalid)\n"
            "  -V, --version    Print version and exit\n"
            "  -h, --help       Print this help and exit\n"
            "\n"
            "Exit status:\n"
            "  0  At least one path matched (or pattern is valid with --check)\n"
            "  1  No path matched\n"
            "  2  Invalid command line or invalid pattern with --check\n",
            GLOBMATCH_VERSION);
}

static int parse_cli(int argc, char **argv, CliOptions *opts) {
    memset(opts, 0, sizeof(*opts));
    opts->action = CMD_MATCH;
    opts->argc = argc;
    opts->argv = argv;

    int i = 1;
    while (i < argc) {
        const char *arg = argv[i];
        if (strcmp(arg, "--") == 0) {
            i++;
            break;
        }
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            opts->action = CMD_HELP;
            return 0;
        }
        if (strcmp(arg, "-V") == 0 || strcmp(arg, "--version") == 0) {
            opts->action = CMD_VERSION;
            return 0;
        }
        if (strcmp(arg, "--check") == 0) {
            opts->action = CMD_CHECK;
        } else if (strcmp(arg, "-p") == 0 || strcmp(arg, "--pathname") == 0) {
            opts->flags |= GLOBMATCH_PATHNAME;
        } else if (strcmp(arg, "-i") == 0 || strcmp(arg, "--casefold") == 0) {
            opts->flags |= GLOBMATCH_CASEFOLD;
        } else if (strcmp(arg, "-e") == 0 || strcmp(arg, "--noescape") == 0) {
            opts->flags |= GLOBMATCH_NOESCAPE;
        } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--period") == 0) {
            opts->flags |= GLOBMATCH_PERIOD;
        } else if (strcmp(arg, "-b") == 0 || strcmp(arg, "--braces") == 0) {
            opts->flags |= GLOBMATCH_BRACES;
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--invert") == 0) {
            opts->invert = 1;
        } else if (strcmp(arg, "-c") == 0 || strcmp(arg, "--count") == 0) {
            opts->count_only = 1;
        } else if (strcmp(arg, "-0") == 0 || strcmp(arg, "--null") == 0) {
            opts->nul_delim = 1;
        } else if (strcmp(arg, "-q") == 0 || strcmp(arg, "--quiet") == 0) {
            opts->quiet = 1;
        } else if (arg[0] == '-' && arg[1] != '\0') {
            fprintf(stderr, "globmatch: unknown option '%s' (see --help)\n", arg);
            return 2;
        } else {
            break;
        }
        i++;
    }

    if (i >= argc) {
        fprintf(stderr, "globmatch: missing pattern (see --help)\n");
        return 2;
    }

    opts->pattern = argv[i++];
    opts->first_path_idx = i;
    return 0;
}

static int test_candidate(const CliOptions *opts, const char *candidate, size_t len) {
    int matched = globmatch_n(opts->pattern, strlen(opts->pattern), candidate, len, opts->flags);
    int selected = opts->invert ? !matched : matched;
    if (selected && !opts->quiet && !opts->count_only) {
        fwrite(candidate, 1u, len, stdout);
        fputc(opts->nul_delim ? '\0' : '\n', stdout);
    }
    return selected;
}

static int run_stdin(const CliOptions *opts) {
    size_t cap = 4096u;
    size_t len = 0u;
    char *buf = (char *)malloc(cap);
    if (buf == NULL) {
        fprintf(stderr, "globmatch: out of memory\n");
        return 2;
    }

    const int delim = opts->nul_delim ? '\0' : '\n';
    unsigned long long matches = 0u;
    int ch;
    while ((ch = fgetc(stdin)) != EOF) {
        if (ch == delim) {
            if (!opts->nul_delim && len > 0u && buf[len - 1u] == '\r') {
                len--;
            }
            if (test_candidate(opts, buf, len)) {
                matches++;
                if (opts->quiet) {
                    free(buf);
                    return 0;
                }
            }
            len = 0u;
            continue;
        }
        if (len + 1u >= cap) {
            size_t next_cap = cap * 2u;
            char *grown = (char *)realloc(buf, next_cap);
            if (grown == NULL) {
                free(buf);
                fprintf(stderr, "globmatch: out of memory\n");
                return 2;
            }
            buf = grown;
            cap = next_cap;
        }
        buf[len++] = (char)ch;
    }

    if (len > 0u) {
        if (!opts->nul_delim && buf[len - 1u] == '\r') {
            len--;
        }
        if (test_candidate(opts, buf, len)) {
            matches++;
        }
    }

    free(buf);
    if (opts->count_only && !opts->quiet) {
        printf("%llu\n", matches);
    }
    return matches > 0u ? 0 : 1;
}

int main(int argc, char **argv) {
    CliOptions opts;
    int parse_rc = parse_cli(argc, argv, &opts);
    if (parse_rc != 0) {
        return parse_rc;
    }

    if (opts.action == CMD_HELP) {
        print_help(stdout);
        return 0;
    }
    if (opts.action == CMD_VERSION) {
        printf("globmatch %s\n", GLOBMATCH_VERSION);
        return 0;
    }
    if (opts.action == CMD_CHECK) {
        size_t err_off = 0u;
        GlobmatchStatus st = globmatch_validate(opts.pattern, strlen(opts.pattern), opts.flags, &err_off);
        if (st != GLOBMATCH_OK) {
            if (!opts.quiet) {
                fprintf(stderr, "globmatch: invalid pattern at offset %lu: %s\n",
                        (unsigned long)err_off, globmatch_status_string(st));
            }
            return 2;
        }
        return 0;
    }

    if (opts.first_path_idx >= opts.argc) {
        return run_stdin(&opts);
    }

    unsigned long long matches = 0u;
    for (int i = opts.first_path_idx; i < opts.argc; i++) {
        if (test_candidate(&opts, opts.argv[i], strlen(opts.argv[i]))) {
            matches++;
            if (opts.quiet) {
                return 0;
            }
        }
    }

    if (opts.count_only && !opts.quiet) {
        printf("%llu\n", matches);
    }
    return matches > 0u ? 0 : 1;
}
