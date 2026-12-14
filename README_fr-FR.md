<!-- Source: README.md (SHA-256: 9c5dec1d45c623e19991d03c143d27b645e70f948429552bc5244cf0a47fb6b9) -->

# globmatch

Bibliothèque C99 mono-en-tête (`include/globmatch.h`) et outil en ligne de commande (`globmatch`) de correspondance de motifs glob en temps linéaire, sans aucune dépendance.

Placé dans le domaine public sous la **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`LicenseRef-PMP-NRL-1.0`). Voir [LICENSE](LICENSE) et [license.progmasoft.com/pmp-nrl/1.0](https://license.progmasoft.com/pmp-nrl/1.0).

*English version: [README.md](README.md)*

## Fonctionnalités

- **Bibliothèque C99 mono-en-tête :** intégrez `include/globmatch.h` directement dans tout projet C99 ou C++ sans dépendance externe ni allocation dynamique lors de la correspondance.
- **Algorithme itératif sans ReDoS :** temps d'exécution polynomial/linéaire garanti (`O(n * m)` dans le pire cas, `O(n + m)` typiquement), sans récursion ni retour arrière exponentiel.
- **Syntaxe glob pratique complète :** `*`, `**` (globstar, y compris `**/` pour zéro répertoire avec `GLOBMATCH_PATHNAME`), `?`, classes de caractères (`[abc]`, `[a-z]`, `[!a-z]`, `[^a-z]`) et échappement `\`.
- **Drapeaux configurables :** `GLOBMATCH_PATHNAME`, `GLOBMATCH_NOESCAPE`, `GLOBMATCH_PERIOD` et `GLOBMATCH_CASEFOLD`.
- **API sûre pour les données binaires :** `globmatch_n` travaille sur des longueurs explicites et gère correctement les octets NUL intégrés.
- **CLI autonome :** filtre des chemins passés en arguments ou sur `stdin` avec `-p/--pathname`, `-i/--casefold`, `-e/--noescape`, `-d/--period`, `-v/--invert` et `-q/--quiet`.

## Utilisation en bibliothèque

Définissez `GLOBMATCH_IMPLEMENTATION` dans un seul fichier `.c` ou `.cpp` avant d'inclure `globmatch.h` :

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

## Utilisation en ligne de commande

```sh
# Filtrer des arguments
globmatch -p 'src/**/*.c' src/main.c src/a/b/util.c README.md

# Filtrer des chemins depuis stdin
find . -type f | globmatch -p './src/**/*.c'

# Vérification silencieuse par code de sortie (0 = correspondance, 1 = aucune, 2 = erreur d'usage)
globmatch -q -i '*.MD' README.md
```

## Compilation et tests

Avec `make` et n'importe quel compilateur C99 (`clang`, `gcc`, `cc`) :

```sh
make
make test
make sanitize
```

Avec [Tazel](https://tazel.net) :

```sh
tazel build //...
tazel test //...
```

Avec libFuzzer (`clang`) :

```sh
make fuzz
```

## Documentation

- [Conception et algorithme](docs/design_fr-FR.md) ([en-US](docs/design.md))

## Licence

Ce projet est publié sous la **Progmasoft Public No Rights License 1.0 (PMP-NRL 1.0)** (`SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0`). Vous pouvez le copier, le modifier, le redistribuer, le relicencier et l'utiliser à toute fin sans restriction, autorisation, attribution ni redevance.
