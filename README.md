# SOKOJOJO!

Un Sokoban en C++17 avec SFML : poussez toutes les caisses sur les objectifs, ou laissez l'IA résoudre le niveau à votre place.

![L'IA en train de résoudre le niveau 4](docs/niveau4.png)

## Fonctionnalités

- 8 niveaux, décrits dans de simples fichiers JSON
- Une IA qui résout le niveau depuis la position actuelle (algorithme A*)
- Compteur de coups, chronomètre et historique des dernières touches
- Affichage qui s'adapte à la taille du niveau

## Commandes

| Touche | Action |
| --- | --- |
| Flèches | Se déplacer / choisir dans le menu |
| Entrée | Valider dans le menu |
| `I` | Lancer l'IA, ou l'arrêter pour reprendre la main |
| `R` | Recommencer le niveau |
| Échap | Revenir au menu |

On peut pousser une seule caisse à la fois, et jamais la tirer. Une caisse posée sur un objectif devient jaune.

## Compilation

Il faut un compilateur C++17, CMake 3.16 ou plus, et **SFML 2.5 ou 2.6** (le jeu n'est pas compatible avec SFML 3).

### Windows (MinGW)

1. Téléchargez [SFML 2.6.2](https://www.sfml-dev.org/download/sfml/2.6.2/), version *GCC 13.1.0 MinGW (SEH) 64-bit*, et décompressez-la, par exemple dans `C:\SFML`.
2. Utilisez un **GCC 13.1 (MSVCRT)**, comme celui indiqué sur la page de SFML ou celui fourni avec Qt (`C:\Qt\Tools\mingw1310_64\bin`). Son dossier `bin` doit être en premier dans le `PATH`.
3. Dans le dossier du projet :

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/SFML"
cmake --build build
.\build\sokojojo.exe
```

Une erreur `undefined reference to _setjmp` signifie que le compilateur ne correspond pas à la version de SFML téléchargée.

Pour donner le jeu à quelqu'un, il suffit de `sokojojo.exe` et du dossier `res/` placé à côté. Aucune DLL n'est nécessaire.

### Linux (Debian, Ubuntu)

```bash
sudo apt install g++ cmake libsfml-dev
cmake -S . -B build
cmake --build build
./build/sokojojo
```

Le paquet `libsfml-dev` doit fournir SFML 2.x.

## Tests

Les tests font résoudre tous les niveaux par l'IA et rejouent ses coups avec les vraies règles du jeu :

```
ctest --test-dir build --output-on-failure
```

## Ajouter un niveau

Créez un fichier dans `res/`, puis ajoutez son chemin à `Carte::levelFiles` dans `carte.cpp`. Au-delà de 9 niveaux, il faudra aussi resserrer la liste du menu.

```json
{
  "nom": "Mon niveau",
  "largeur": 6,
  "hauteur": 3,
  "personnage": [1, 1],
  "caisses": [[2, 1]],
  "objectifs": [[4, 1]],
  "murs": [
    [0,0],[1,0],[2,0],[3,0],[4,0],[5,0],
    [0,1],[5,1],
    [0,2],[1,2],[2,2],[3,2],[4,2],[5,2]
  ]
}
```

Les positions sont au format `[x, y]`, à partir de `[0, 0]` en haut à gauche. Il faut autant de caisses que d'objectifs.

## Comment fonctionne l'IA

- **Poussées** : l'IA cherche une suite de poussées de caisses, pas de pas. Les déplacements entre deux poussées sont calculés à la fin.
- **Heuristique** : elle affecte chaque caisse à un objectif différent, au coût total minimal en nombre de poussées.
- **Impasses** : elle écarte les cases d'où une caisse ne peut plus atteindre d'objectif, ainsi que les blocs 2x2 impossibles à bouger.
- **Compromis** : l'heuristique est pondérée pour aller vite. La solution trouvée est valide, mais pas toujours la plus courte.

## Organisation

| Fichier | Rôle |
| --- | --- |
| `main.cpp` | Fenêtre et boucle principale |
| `game.cpp` | Déroulement d'une partie |
| `carte.cpp` | Chargement et affichage des niveaux |
| `joueur.cpp` | Déplacements et poussées |
| `ai.cpp` | Résolution automatique |
| `menu.cpp` | Menus, informations à l'écran, victoire |
| `res/` | Niveaux, images et police |
| `site/` | Site de présentation du jeu |
| `tests/` | Tests automatiques |

## Crédits

Développé par Josias Tite et Siahn Place Denais.

Le concept original de Sokoban a été créé par Hiroyuki Imabayashi en 1981. Le projet utilise [SFML](https://www.sfml-dev.org/), [JSON for Modern C++](https://github.com/nlohmann/json) et la police [Press Start 2P](https://fonts.google.com/specimen/Press+Start+2P).
