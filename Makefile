# SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0
CC ?= cc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude
SAN_FLAGS ?= -std=c99 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

.PHONY: all test sanitize fuzz clean

all: build/globmatch

build:
	mkdir -p build

build/globmatch: src/main.c include/globmatch.h | build
	$(CC) $(CFLAGS) src/main.c -o $@

build/test_globmatch: tests/test_globmatch.c include/globmatch.h | build
	$(CC) $(CFLAGS) tests/test_globmatch.c -o $@

test: build/test_globmatch build/globmatch
	./build/test_globmatch
	./build/globmatch --version
	./build/globmatch -p 'src/**/*.c' src/main.c src/a/b/c.c src/main.h | grep -qx 'src/main.c'
	./build/globmatch -q -p 'src/**/*.c' src/a/b/c.c
	! ./build/globmatch -q -p 'src/**/*.c' src/main.h

sanitize: tests/test_globmatch.c include/globmatch.h | build
	$(CC) $(SAN_FLAGS) tests/test_globmatch.c -o build/test_globmatch_san
	./build/test_globmatch_san

fuzz: fuzz/fuzz_globmatch.c include/globmatch.h | build
	clang -std=c99 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=fuzzer,address,undefined -Iinclude fuzz/fuzz_globmatch.c -o build/fuzz_globmatch
	./build/fuzz_globmatch -max_total_time=10 -max_len=256

clean:
	rm -rf build .tazel
