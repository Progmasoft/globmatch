# globmatch

Zero-dependency, linear-time single-header C99 glob matching library (`include/globmatch.h`) and command-line utility (`globmatch`).

Released into the public domain under the **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`LicenseRef-PMP-NRL-1.0`). See [LICENSE](LICENSE) and [license.progmasoft.com/pmp-nrl/1.0](https://license.progmasoft.com/pmp-nrl/1.0).

*Version française : [README_fr-FR.md](README_fr-FR.md)*

## Features

- **Single-header C99 library:** drop `include/globmatch.h` into any C99 or C++ project with zero external dependencies and zero heap allocations during matching.
- **ReDoS-free iterative algorithm:** guaranteed linear/polynomial worst-case time (`O(n * m)` worst case, `O(n + m)` typical) with no recursion and no exponential backtracking.
- **Full practical glob syntax:** `*`, `**` (globstar, including zero-directory `**/` under `GLOBMATCH_PATHNAME`), `?`, character classes (`[abc]`, `[a-z]`, `[!a-z]`, `[^a-z]`), and `\` escaping.
- **Configurable flags:** `GLOBMATCH_PATHNAME`, `GLOBMATCH_NOESCAPE`, `GLOBMATCH_PERIOD`, and `GLOBMATCH_CASEFOLD`.
- **Binary-safe API:** `globmatch_n` operates on explicit lengths and safely handles embedded NUL bytes.
- **Standalone CLI:** filter command-line paths or `stdin` lines with `-p/--pathname`, `-i/--casefold`, `-e/--noescape`, `-d/--period`, `-v/--invert`, and `-q/--quiet`.

## Library Usage

Define `GLOBMATCH_IMPLEMENTATION` in exactly one `.c` or `.cpp` file before including `globmatch.h`:

```c
#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"

#include <stdio.h>

int main(void) {
    if (globmatch("src/**/*.c", "src/core/parser.c", GLOBMATCH_PATHNAME)) {
        puts("matched");
    }
    return 0;
}
```

## CLI Usage

```sh
# Match arguments
globmatch -p 'src/**/*.c' src/main.c src/a/b/util.c README.md

# Filter paths from stdin
find . -type f | globmatch -p './src/**/*.c'

# Quiet exit-status check (0 = match, 1 = no match, 2 = invalid usage)
globmatch -q -i '*.MD' README.md
```

## Building and Testing

With `make` and any C99 compiler (`clang`, `gcc`, `cc`):

```sh
make
make test
make sanitize
```

With [Tazel](https://tazel.net):

```sh
tazel build //...
tazel test //...
```

With libFuzzer (`clang`):

```sh
make fuzz
```

## Documentation

- [Design & Algorithm](docs/design.md) ([fr-FR](docs/design_fr-FR.md))

## License

This project is dedicated under the **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0`). You may copy, modify, redistribute, relicense, and use it for any purpose without restriction, permission, attribution, or fee.
