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
    CMD_HELP,
    CMD_VERSION
} CliAction;

typedef struct {
    CliAction action;
    unsigned int flags;
    int quiet;
    int invert;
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
            "\n"
            "When no paths are given on the command line, candidate lines are read from stdin.\n"
            "\n"
            "Options:\n"
            "  -p, --pathname   Treat '/' as a path separator\n"
            "  -i, --casefold   Match ASCII letters case-insensitively\n"
            "  -e, --noescape   Disable backslash escaping\n"
            "  -d, --period     Require leading '.' to be matched explicitly\n"
            "  -v, --invert     Select non-matching paths\n"
            "  -q, --quiet      Suppress output; communicate via exit status only\n"
            "  -V, --version    Print version and exit\n"
            "  -h, --help       Print this help and exit\n"
            "\n"
            "Exit status:\n"
            "  0  At least one path matched\n"
            "  1  No path matched\n"
            "  2  Invalid command line\n",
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
        if (strcmp(arg, "-p") == 0 || strcmp(arg, "--pathname") == 0) {
            opts->flags |= GLOBMATCH_PATHNAME;
        } else if (strcmp(arg, "-i") == 0 || strcmp(arg, "--casefold") == 0) {
            opts->flags |= GLOBMATCH_CASEFOLD;
        } else if (strcmp(arg, "-e") == 0 || strcmp(arg, "--noescape") == 0) {
            opts->flags |= GLOBMATCH_NOESCAPE;
        } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--period") == 0) {
            opts->flags |= GLOBMATCH_PERIOD;
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--invert") == 0) {
            opts->invert = 1;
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
    if (selected && !opts->quiet) {
        fwrite(candidate, 1u, len, stdout);
        fputc('\n', stdout);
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

    int any_match = 0;
    int ch;
    while ((ch = fgetc(stdin)) != EOF) {
        if (ch == '\n') {
            if (len > 0u && buf[len - 1u] == '\r') {
                len--;
            }
            if (test_candidate(opts, buf, len)) {
                any_match = 1;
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
        if (buf[len - 1u] == '\r') {
            len--;
        }
        if (test_candidate(opts, buf, len)) {
            any_match = 1;
        }
    }

    free(buf);
    return any_match ? 0 : 1;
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

    if (opts.first_path_idx >= opts.argc) {
        return run_stdin(&opts);
    }

    int any_match = 0;
    for (int i = opts.first_path_idx; i < opts.argc; i++) {
        if (test_candidate(&opts, opts.argv[i], strlen(opts.argv[i]))) {
            any_match = 1;
            if (opts.quiet) {
                return 0;
            }
        }
    }

    return any_match ? 0 : 1;
}
