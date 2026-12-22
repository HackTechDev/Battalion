# Battalion 2004

*Des monstres, des explosions, de la destruction. Vous avez vu les films, vous savez quoi faire.*

Battalion est un jeu 3D en C et OpenGL dans lequel vous incarnez un monstre géant qui rase des villes pendant que l'armée tente de l'arrêter. Le jeu original a été écrit par Andrew Johnson (1994-1996) ; cette version 2004 est l'œuvre de Jaime Alemany.

La version 2004 apporte trois villes à détruire (Kasperville, Andyville et Garden-City), le son 3D avec OpenAL, la gestion de la fenêtre et du clavier avec GLUT et des textures au format TGA. Le contrôle à la souris et le jeu en réseau de la version d'origine n'y sont plus disponibles.

## Installation

Sous Ubuntu ou Debian :

```sh
sudo apt install build-essential libglu1-mesa-dev freeglut3-dev libopenal-dev libalut-dev
```

Compilation avec le son (branche `dev`) :

```sh
make CC="gcc -std=gnu89 -D_GNU_SOURCE" AUDIOLIB="-lopenal -lalut"
```

Compilation sans le son (branche `master`) :

```sh
make CC="gcc -std=gnu89 -D_GNU_SOURCE"
```

Ces options sont nécessaires avec les versions récentes de GCC : le code date d'avant les normes C actuelles et `make` seul échoue.

Pour la version espagnole, ajoutez `LANGUAGEDEF=-DSPANISHLANG`. Pour Windows, le dépôt contient les projets Dev-C++ d'origine (`battalion2004_en.dev` et `battalion2004_es.dev`).

## Lancement

Depuis la racine du dépôt :

```sh
./battalion
./battalion -f 1024x768:32    # plein écran
```

> **Problème connu** : le jeu peut s'arrêter au démarrage avec le message « stack smashing detected », à cause d'un tampon trop petit dans `loadLevel()` (`main.c`). Ce bug n'est pas encore corrigé.

## Comment jouer

Le jeu démarre en mode démonstration. Appuyez sur `Espace` pour afficher le menu, puis choisissez votre monstre :

| Touche | Monstre |
|---|---|
| `6` | Googelon |
| `7` | Techs |
| `8` | The Vapour |
| `9` | Flutter |

Détruisez tous les bâtiments d'une ville pour passer à la suivante. Se déplacer et attaquer consomme de l'énergie, qui se régénère peu à peu ; à zéro, votre monstre meurt.

### Commandes

| Touche | Action |
|---|---|
| Flèches haut / bas | Avancer / reculer |
| Flèches gauche / droite | Tourner |
| `X` | Attaquer |
| `A` / `Z` | Incliner la tête |
| `1` / `2` / `3` / `4` | Vue monstre / aérienne / armée / carte |
| `I` `J` `K` `L` | Faire pivoter la vue aérienne |
| `Q` / `W` | Rapprocher / éloigner la carte |
| `D` | Changer le niveau de détail |
| `S` / `M` | Activer ou couper le son / la musique |
| `P` | Pause |
| `Échap` | Quitter |

## Configuration

| Variable d'environnement | Rôle |
|---|---|
| `BATTALIONDATADIR` | Dossier des données (par défaut `./battalion.data/`) ; les sons sont toujours lus dans `./battalion.data/` |
| `BATTALIONSCOREDIR` | Dossier du fichier de scores `battalion_hiscore` (par défaut `.`) |
| `BATTALIONSCOREUNIQUE` | Si définie, ne garde que le meilleur score de chaque joueur |

Les villes sont décrites par des fichiers texte dans `battalion.data/data/`. Leur format est expliqué à la fin de chaque fichier.

## Licence

Battalion est Copyright © 1994-1996 Andrew Johnson, tous droits réservés. Le jeu est gratuit et peut être redistribué en entier à des fins non commerciales, avec sa notice de copyright. **Les versions modifiées ne peuvent pas être distribuées sans l'accord préalable de l'auteur.**

Le texte complet se trouve dans [README.txt](README.txt) ; les notes de la version 2004 sont dans [README_2004.txt](README_2004.txt).
