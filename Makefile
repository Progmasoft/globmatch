# SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0
CC ?= cc
CXX ?= c++
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude
SAN_FLAGS ?= -std=c99 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

.PHONY: all test test-cpp test-cli sanitize bench fuzz clean

all: build/globmatch

build:
	mkdir -p build

build/globmatch: src/main.c include/globmatch.h | build
	$(CC) $(CFLAGS) src/main.c -o $@

build/test_globmatch: tests/test_globmatch.c include/globmatch.h | build
	$(CC) $(CFLAGS) tests/test_globmatch.c -o $@

build/test_cpp: tests/test_cpp.cpp include/globmatch.h | build
	$(CXX) $(CXXFLAGS) tests/test_cpp.cpp -o $@

build/bench_globmatch: bench/bench_globmatch.c include/globmatch.h | build
	$(CC) $(CFLAGS) bench/bench_globmatch.c -o $@

test: build/test_globmatch build/globmatch
	./build/test_globmatch
	bash tests/test_cli.sh ./build/globmatch

test-cpp: build/test_cpp
	./build/test_cpp

sanitize: tests/test_globmatch.c include/globmatch.h | build
	$(CC) $(SAN_FLAGS) tests/test_globmatch.c -o build/test_globmatch_san
	./build/test_globmatch_san

bench: build/bench_globmatch
	./build/bench_globmatch

fuzz: fuzz/fuzz_globmatch.c include/globmatch.h | build
	clang -std=c99 -O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=fuzzer,address,undefined -Iinclude fuzz/fuzz_globmatch.c -o build/fuzz_globmatch
	./build/fuzz_globmatch -max_total_time=10 -max_len=256

clean:
	rm -rf build .tazel
