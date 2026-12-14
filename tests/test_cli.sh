#!/usr/bin/env bash
# SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0
set -euo pipefail

BIN="${1:-./build/globmatch}"

echo "Testing CLI binary: $BIN"

# Version and help
"$BIN" --version | grep -qx "globmatch 0.2.0"
"$BIN" --help | grep -q "Usage:"

# Basic and pathname + globstar + braces
out=$("$BIN" -p -b 'src/**/*.{c,h}' src/main.c src/a/b/util.h src/a/b/readme.md)
test "$out" = $'src/main.c\nsrc/a/b/util.h'

# Count mode
cnt=$("$BIN" -p -b -c 'src/**/*.{c,h}' src/main.c src/a/b/util.h src/a/b/readme.md)
test "$cnt" = "2"

# Invert mode
inv=$("$BIN" -v '*.c' a.c b.h c.c)
test "$inv" = "b.h"

# Quiet exit codes (0 = match, 1 = no match, 2 = invalid usage)
"$BIN" -q -i '*.MD' README.md
! "$BIN" -q '*.rs' README.md
set +e
"$BIN" --does-not-exist '*.c' 2>/dev/null
rc=$?
set -e
test "$rc" -eq 2

# Pattern syntax validation (--check)
"$BIN" --check -b 'src/**/*.{c,h}'
set +e
"$BIN" --check '[z-a]' 2>/dev/null
rc=$?
set -e
test "$rc" -eq 2

# Stdin newline mode
stdin_out=$(printf 'a.c\nb.h\nc.c\n' | "$BIN" '*.c')
test "$stdin_out" = $'a.c\nc.c'

# Stdin NUL-delimited mode (-0)
nul_cnt=$(printf 'src/a.c\0src/b.h\0src/c.c\0' | "$BIN" -0 -c -p 'src/*.c')
test "$nul_cnt" = "2"

echo "PASSED: CLI integration tests."
