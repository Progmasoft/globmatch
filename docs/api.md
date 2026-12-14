# globmatch API Reference

*Version française : [api_fr-FR.md](api_fr-FR.md)*

## Integration

Include `include/globmatch.h` in any C99 or C++17 translation unit. Define `GLOBMATCH_IMPLEMENTATION` in **one** source file before including the header:

```c
#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"
```

## Flags

| Flag | Bit | Behavior |
|---|---|---|
| `GLOBMATCH_NONE` | `0` | Default mode (`/` is an ordinary character, `\` escapes, case-sensitive). |
| `GLOBMATCH_PATHNAME` | `1 << 0` | `*`, `?`, and `[...]` do not match `/`; `**/` at a path boundary matches zero or more directories. |
| `GLOBMATCH_NOESCAPE` | `1 << 1` | Disables `\` escaping; backslashes match literally. |
| `GLOBMATCH_PERIOD` | `1 << 2` | Leading `.` (at index 0 or after `/` under `GLOBMATCH_PATHNAME`) must be matched explicitly. |
| `GLOBMATCH_CASEFOLD` | `1 << 3` | Case-insensitive ASCII matching (including ranges and `[:lower:]`/`[:upper:]`). |
| `GLOBMATCH_BRACES` | `1 << 4` | Enables bounded `{a,b,c}` alternation (`GLOBMATCH_MAX_BRACE_DEPTH = 8`, `GLOBMATCH_MAX_BRACE_BRANCHES = 1024`). |

## Functions

### `globmatch`
```c
int globmatch(const char *pattern, const char *text, unsigned int flags);
```
Matches NUL-terminated `text` against NUL-terminated `pattern`. Returns `1` on match, `0` on mismatch or if either pointer is `NULL`.

### `globmatch_n`
```c
int globmatch_n(const char *pattern, size_t pattern_len,
                const char *text, size_t text_len,
                unsigned int flags);
```
Length-delimited, binary-safe variant supporting embedded NUL bytes. Performs zero heap allocations in standard mode (and in `GLOBMATCH_BRACES` mode for expanded patterns up to 2048 bytes).

### `globmatch_validate` & `globmatch_status_string`
```c
GlobmatchStatus globmatch_validate(const char *pattern, size_t pattern_len,
                                   unsigned int flags, size_t *error_offset);
const char *globmatch_status_string(GlobmatchStatus status);
```
Validates pattern syntax without matching. On error, stores the 0-based byte offset in `*error_offset` (if non-NULL) and returns one of:
- `GLOBMATCH_OK`
- `GLOBMATCH_ERR_NULL`
- `GLOBMATCH_ERR_UNTERMINATED_CLASS`
- `GLOBMATCH_ERR_TRAILING_ESCAPE`
- `GLOBMATCH_ERR_INVALID_CLASS`
- `GLOBMATCH_ERR_INVALID_RANGE`
- `GLOBMATCH_ERR_UNTERMINATED_BRACE`

### `globmatch_is_literal` & `globmatch_literal_prefix`
```c
int globmatch_is_literal(const char *pattern, size_t pattern_len, unsigned int flags);
size_t globmatch_literal_prefix(const char *pattern, size_t pattern_len, unsigned int flags);
```
`globmatch_is_literal` returns `1` when `pattern` contains no unescaped wildcard metacharacters. `globmatch_literal_prefix` returns the byte length before the first metacharacter, allowing directory walkers to prune traversal early.
