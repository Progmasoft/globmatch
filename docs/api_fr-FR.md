<!-- Source: docs/api.md (SHA-256: 0c0c627fddb6f8bf69830de5bd615740976f3f17e9c4ea54edae3cad4ddc7413) -->

# Référence de l'API globmatch

*English version: [api.md](api.md)*

## Intégration

Incluez `include/globmatch.h` dans toute unité de traduction C99 ou C++17. Définissez `GLOBMATCH_IMPLEMENTATION` dans **un seul** fichier source avant d'inclure l'en-tête :

```c
#define GLOBMATCH_IMPLEMENTATION
#include "globmatch.h"
```

## Drapeaux

| Drapeau | Bit | Comportement |
|---|---|---|
| `GLOBMATCH_NONE` | `0` | Mode par défaut (`/` ordinaire, échappement `\`, sensible à la casse). |
| `GLOBMATCH_PATHNAME` | `1 << 0` | `*`, `?` et `[...]` ne correspondent pas à `/` ; `**/` sur une frontière de chemin correspond à zéro ou plusieurs répertoires. |
| `GLOBMATCH_NOESCAPE` | `1 << 1` | Désactive l'échappement `\` ; les antislashs correspondent littéralement. |
| `GLOBMATCH_PERIOD` | `1 << 2` | Un `.` initial (à l'index 0 ou après `/` avec `GLOBMATCH_PATHNAME`) doit être écrit explicitement. |
| `GLOBMATCH_CASEFOLD` | `1 << 3` | Correspondance ASCII insensible à la casse (y compris les plages et `[:lower:]`/`[:upper:]`). |
| `GLOBMATCH_BRACES` | `1 << 4` | Active l'alternance bornée `{a,b,c}` (`GLOBMATCH_MAX_BRACE_DEPTH = 8`, `GLOBMATCH_MAX_BRACE_BRANCHES = 1024`). |

## Fonctions

### `globmatch`
```c
int globmatch(const char *pattern, const char *text, unsigned int flags);
```
Compare la chaîne `text` (terminée par NUL) au motif `pattern` (terminé par NUL). Retourne `1` en cas de correspondance, `0` sinon ou si l'un des pointeurs est `NULL`.

### `globmatch_n`
```c
int globmatch_n(const char *pattern, size_t pattern_len,
                const char *text, size_t text_len,
                unsigned int flags);
```
Variante délimitée par longueur et sûre pour les octets NUL intégrés. N'effectue aucune allocation dynamique en mode standard (et en mode `GLOBMATCH_BRACES` pour les motifs développés jusqu'à 2048 octets).

### `globmatch_validate` et `globmatch_status_string`
```c
GlobmatchStatus globmatch_validate(const char *pattern, size_t pattern_len,
                                   unsigned int flags, size_t *error_offset);
const char *globmatch_status_string(GlobmatchStatus status);
```
Valide la syntaxe d'un motif sans exécuter de correspondance. En cas d'erreur, écrit le décalage d'octet (base 0) dans `*error_offset` (si non NULL) et retourne l'un des codes suivants :
- `GLOBMATCH_OK`
- `GLOBMATCH_ERR_NULL`
- `GLOBMATCH_ERR_UNTERMINATED_CLASS`
- `GLOBMATCH_ERR_TRAILING_ESCAPE`
- `GLOBMATCH_ERR_INVALID_CLASS`
- `GLOBMATCH_ERR_INVALID_RANGE`
- `GLOBMATCH_ERR_UNTERMINATED_BRACE`

### `globmatch_is_literal` et `globmatch_literal_prefix`
```c
int globmatch_is_literal(const char *pattern, size_t pattern_len, unsigned int flags);
size_t globmatch_literal_prefix(const char *pattern, size_t pattern_len, unsigned int flags);
```
`globmatch_is_literal` retourne `1` lorsque `pattern` ne contient aucun métacaractère non échappé. `globmatch_literal_prefix` retourne la longueur en octets avant le premier métacaractère, permettant aux parcours de répertoires d'élaguer l'exploration.
