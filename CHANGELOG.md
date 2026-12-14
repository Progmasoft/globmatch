# Changelog

All notable changes to `globmatch` are documented in this file.

## [0.2.0] - 2026-12-15

### Added
- ASCII POSIX character classes inside `[...]`: `[:alnum:]`, `[:alpha:]`, `[:blank:]`, `[:cntrl:]`, `[:digit:]`, `[:graph:]`, `[:lower:]`, `[:print:]`, `[:punct:]`, `[:space:]`, `[:upper:]`, and `[:xdigit:]`.
- Bounded brace alternation `{a,b,c}` via `GLOBMATCH_BRACES` (`GLOBMATCH_MAX_BRACE_DEPTH = 8`, `GLOBMATCH_MAX_BRACE_BRANCHES = 1024`).
- Pattern validation and introspection API: `globmatch_validate`, `globmatch_status_string`, `globmatch_is_literal`, and `globmatch_literal_prefix`.
- CLI flags: `-b/--braces`, `-c/--count`, `-0/--null` (NUL-delimited stdin/stdout), and `--check` (pattern syntax validation).
- Strict C++17 compatibility test (`tests/test_cpp.cpp`), CLI integration test suite (`tests/test_cli.sh`), microbenchmark (`bench/bench_globmatch.c`), API reference (`docs/api.md`, `docs/api_fr-FR.md`), and automated multi-platform release workflow (`.github/workflows/release.yml`).

## [0.1.0] - 2026-12-15

### Added
- Initial release of `include/globmatch.h` (single-header C99 linear-time glob matcher with `*`, `**`, `?`, `[...]`, `\`, and `GLOBMATCH_{PATHNAME,NOESCAPE,PERIOD,CASEFOLD}`).
- Standalone `globmatch` CLI utility, unit/ReDoS test suite, libFuzzer harness, Tazel build files, Makefile, and CI.
- Dedicated under the Progmasoft Public No Rights License 1.0 (`LicenseRef-PMP-NRL-1.0`).
