# globmatch

Zero-dependency, linear-time single-header C99/C++17 glob matching library (`include/globmatch.h`) and command-line utility (`globmatch`).

Released into the public domain under the **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`LicenseRef-PMP-NRL-1.0`). See [LICENSE](LICENSE) and [license.progmasoft.com/pmp-nrl/1.0](https://license.progmasoft.com/pmp-nrl/1.0).

*Version française : [README_fr-FR.md](README_fr-FR.md)*

## Support

globmatch is complete: it gets **security fixes only, until 25 December 2028**, and no new features. After that the
repository is archived. Report a security problem privately to [support@progmasoft.com](mailto:support@progmasoft.com).

## Features

- **Single-header C99 & C++17 library:** drop `include/globmatch.h` into any C99 or C++ project with zero external dependencies and zero heap allocations in standard matching.
- **ReDoS-free iterative core:** guaranteed polynomial/linear worst-case time (`O(n * m)` worst case, `O(n + m)` typical) with no recursion and no exponential backtracking.
- **Rich glob syntax:** `*`, `**` (globstar, including zero-directory `**/` under `GLOBMATCH_PATHNAME`), `?`, `[...]` ranges/negation, all 12 ASCII POSIX character classes (`[:alpha:]`, `[:digit:]`, `[:xdigit:]`, etc.), bounded `{a,b,c}` brace alternation (`GLOBMATCH_BRACES`), and `\` escaping.
- **Validation & introspection API:** `globmatch_validate` (with exact error offset and `globmatch_status_string`), `globmatch_is_literal`, and `globmatch_literal_prefix` for directory-walker pruning.
- **Binary-safe API:** `globmatch_n` operates on explicit lengths and safely handles embedded NUL bytes.
- **Power-user CLI:** filter command-line paths or `stdin` (`-p/--pathname`, `-i/--casefold`, `-e/--noescape`, `-d/--period`, `-b/--braces`, `-v/--invert`, `-c/--count`, `-0/--null`, `-q/--quiet`, `--check`).

## Library Usage

Define `GLOBMATCH_IMPLEMENTATION` in exactly one `.c` or `.cpp` file before including `globmatch.h`:

```c
#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    const char *pattern = "src/**/*.{c,h}";
    size_t err_off = 0;

    if (globmatch_validate(pattern, strlen(pattern), GLOBMATCH_PATHNAME | GLOBMATCH_BRACES, &err_off) != GLOBMATCH_OK) {
        fprintf(stderr, "invalid pattern at offset %zu\n", err_off);
        return 1;
    }

    if (globmatch(pattern, "src/core/parser.c", GLOBMATCH_PATHNAME | GLOBMATCH_BRACES)) {
        puts("matched");
    }
    return 0;
}
```

## CLI Usage

```sh
# Match arguments with globstar and brace alternation
globmatch -p -b 'src/**/*.{c,h}' src/main.c src/a/b/util.h README.md

# Count NUL-delimited paths from find -print0
find . -type f -print0 | globmatch -0 -c -p './src/**/*.c'

# Validate a pattern in CI scripts (0 = valid, 2 = invalid with byte offset)
globmatch --check -b 'src/**/*.{c,h}'
```

## Building, Testing, and Benchmarking

With `make` and any C99/C++17 compiler (`clang`, `gcc`):

```sh
make
make test
make test-cpp
make sanitize
make bench
make fuzz
```

With [Tazel](https://tazel.net):

```sh
tazel build //...
tazel test //...
```

## Documentation

- [API Reference](docs/api.md) ([fr-FR](docs/api_fr-FR.md))
- [Design & Algorithm](docs/design.md) ([fr-FR](docs/design_fr-FR.md))
- [Changelog](CHANGELOG.md)

## License

This project is dedicated under the **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0`). You may copy, modify, redistribute, relicense, and use it for any purpose without restriction, permission, attribution, or fee.
