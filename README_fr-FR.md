<!-- Source: README.md (SHA-256: 27baafae8204f653825131de45f66a108ce520bc868e8d130b7545f92d6a61b3) -->

# globmatch

Bibliothèque C99/C++17 mono-en-tête (`include/globmatch.h`) et outil en ligne de commande (`globmatch`) de correspondance de motifs glob en temps linéaire, sans aucune dépendance.

Placé dans le domaine public sous la **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`LicenseRef-PMP-NRL-1.0`). Voir [LICENSE](LICENSE) et [license.progmasoft.com/pmp-nrl/1.0](https://license.progmasoft.com/pmp-nrl/1.0).

*English version: [README.md](README.md)*

## Support

globmatch est terminé : il ne reçoit **que des correctifs de sécurité, jusqu'au 25 décembre 2028**, et aucune nouvelle
fonctionnalité. Le dépôt est ensuite archivé. Signalez un problème de sécurité en privé à
[support@progmasoft.com](mailto:support@progmasoft.com).

## Fonctionnalités

- **Bibliothèque C99 et C++17 mono-en-tête :** intégrez `include/globmatch.h` dans tout projet C99 ou C++ sans dépendance externe ni allocation dynamique en mode standard.
- **Noyau itératif sans ReDoS :** temps d'exécution polynomial/linéaire garanti (`O(n * m)` dans le pire cas, `O(n + m)` typiquement), sans récursion ni retour arrière exponentiel.
- **Syntaxe glob complète :** `*`, `**` (globstar, y compris `**/` pour zéro répertoire avec `GLOBMATCH_PATHNAME`), `?`, plages et négation `[...]`, les 12 classes POSIX ASCII (`[:alpha:]`, `[:digit:]`, `[:xdigit:]`, etc.), alternance bornée `{a,b,c}` (`GLOBMATCH_BRACES`) et échappement `\`.
- **API de validation et d'introspection :** `globmatch_validate` (avec décalage d'erreur exact et `globmatch_status_string`), `globmatch_is_literal` et `globmatch_literal_prefix` pour l'élagage de parcours de répertoires.
- **API sûre pour les données binaires :** `globmatch_n` travaille sur des longueurs explicites et gère correctement les octets NUL intégrés.
- **CLI avancée :** filtre des chemins en arguments ou sur `stdin` (`-p/--pathname`, `-i/--casefold`, `-e/--noescape`, `-d/--period`, `-b/--braces`, `-v/--invert`, `-c/--count`, `-0/--null`, `-q/--quiet`, `--check`).

## Utilisation en bibliothèque

Définissez `GLOBMATCH_IMPLEMENTATION` dans un seul fichier `.c` ou `.cpp` avant d'inclure `globmatch.h` :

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

## Utilisation en ligne de commande

```sh
# Filtrer des arguments avec globstar et alternance d'accolades
globmatch -p -b 'src/**/*.{c,h}' src/main.c src/a/b/util.h README.md

# Compter des chemins séparés par NUL depuis find -print0
find . -type f -print0 | globmatch -0 -c -p './src/**/*.c'

# Valider un motif dans un script CI (0 = valide, 2 = invalide avec décalage d'octet)
globmatch --check -b 'src/**/*.{c,h}'
```

## Compilation, tests et benchmarks

Avec `make` et un compilateur C99/C++17 (`clang`, `gcc`) :

```sh
make
make test
make test-cpp
make sanitize
make bench
make fuzz
```

Avec [Tazel](https://tazel.net) :

```sh
tazel build //...
tazel test //...
```

## Documentation

- [Référence de l'API](docs/api_fr-FR.md) ([en-US](docs/api.md))
- [Conception et algorithme](docs/design_fr-FR.md) ([en-US](docs/design.md))
- [Journal des modifications](CHANGELOG.md)

## Licence

Ce projet est publié sous la **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0`). Vous pouvez le copier, le modifier, le redistribuer, le relicencier et l'utiliser à toute fin sans restriction, autorisation, attribution ni redevance.
