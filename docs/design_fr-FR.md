<!-- Source: docs/design.md (SHA-256: 22cdf4a65e82c1da6ea81f767d6015f0c39728f80be53b383cbb399316aa8d88) -->

# Conception et algorithme de globmatch

*English version: [design.md](design.md)*

## Objectifs

1. **Zéro dépendance et zéro allocation :** `globmatch_n` n'utilise que des scalaires sur la pile et les en-têtes standard `<stddef.h>` / `<string.h>`.
2. **Latence prévisible dans le pire cas :** des motifs ou chemins non fiables ne doivent jamais déclencher de retour arrière exponentiel (ReDoS).
3. **Sémantique de chemin claire :** `GLOBMATCH_PATHNAME` isole `*` et `?` dans un seul segment de chemin tandis que `**` traverse `/`.

## Correspondance itérative par points de reprise

Les moteurs glob récursifs créent deux branches à chaque `*`, provoquant un temps `O(2^n)` dans le pire cas sur des entrées telles que `*a*a*a*a...b` face à `aaaa...`.

`globmatch_n` élimine totalement la récursion en maintenant deux points de reprise à progression strictement croissante :

- `(star_p, star_t)` : le dernier joker `*` simple. En cas d'échec, `star_t` avance d'un caractère différent de `/` (en respectant `GLOBMATCH_PERIOD`) et la correspondance reprend à `star_p`.
- `(gstar_p, gstar_t)` : le dernier globstar `**`. Écrit `**/` sur une frontière de répertoire avec `GLOBMATCH_PATHNAME`, `globmatch_n` tente d'abord zéro répertoire (en sautant `**/`), puis avance `gstar_t` directement après le `/` suivant en cas d'échec.

Comme `star_t` et `gstar_t` avancent de façon monotone jusqu'à `text_len`, chaque retour arrière progresse strictement. Aucune pile récursive ni allocation sur le tas n'est utilisée.

## Cas limites

- **`[` non fermé :** traité comme un caractère littéral `'['` sans erreur ni lecture hors limites.
- **`\` isolé en fin de motif :** lorsque l'échappement est actif (`GLOBMATCH_NOESCAPE` absent), un antislash final échoue proprement.
- **`.` initial (`GLOBMATCH_PERIOD`) :** les jokers (`*`, `**`, `?`, `[...]`) ne correspondent pas à un point initial à l'index 0 ni juste après `/` sous `GLOBMATCH_PATHNAME`.
- **Octets NUL intégrés :** `globmatch_n` s'appuie uniquement sur `pattern_len` et `text_len`, sans jamais appeler `strlen`.
