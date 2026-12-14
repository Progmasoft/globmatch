# globmatch Design & Algorithm

*Version française : [design_fr-FR.md](design_fr-FR.md)*

## Goals

1. **Zero dependencies & zero allocations:** `globmatch_n` uses only stack scalars and standard `<stddef.h>` / `<string.h>`.
2. **Predictable worst-case latency:** untrusted patterns and paths must never trigger exponential backtracking (ReDoS).
3. **Clear path semantics:** `GLOBMATCH_PATHNAME` isolates `*` and `?` within a single path segment while `**` spans across `/`.

## Iterative Checkpoint Matching

Recursive glob matchers split into two branches at every `*`, leading to `O(2^n)` worst-case runtime on inputs such as `*a*a*a*a...b` against `aaaa...`.

`globmatch_n` avoids recursion completely by maintaining two forward-only checkpoints:

- `(star_p, star_t)`: the most recent single `*` wildcard. When a mismatch occurs, `star_t` advances by one non-`/` character (respecting `GLOBMATCH_PERIOD`) and pattern matching resumes at `star_p`.
- `(gstar_p, gstar_t)`: the most recent `**` globstar. When written as `**/` at a path boundary under `GLOBMATCH_PATHNAME`, `globmatch_n` first attempts a zero-directory match (jumping past `**/`), and on backtrack advances `gstar_t` directly to the character after the next `/`.

Because `star_t` and `gstar_t` advance monotonically up to `text_len`, every mismatch makes strictly forward progress. No recursion stack is used, and heap allocation is never performed.

## Edge Cases

- **Unterminated `[`:** treated as a literal `'['` character rather than an error or out-of-bounds read.
- **Trailing lone `\`:** when escaping is enabled (`GLOBMATCH_NOESCAPE` not set), a trailing backslash has no character to escape and fails to match.
- **Leading `.` (`GLOBMATCH_PERIOD`):** wildcards (`*`, `**`, `?`, `[...]`) do not match a leading dot at index 0 or immediately after `/` under `GLOBMATCH_PATHNAME`.
- **Embedded NUL bytes:** `globmatch_n` relies strictly on `pattern_len` and `text_len`, never calling `strlen`.
