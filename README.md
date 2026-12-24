# Battalion 2004

*Des monstres, des explosions, de la destruction. Vous avez vu les films, vous savez quoi faire.*

![Mekagon incendie Monstropolis, la nuit](captures/nuit.jpg)

Battalion est un jeu 3D en C et OpenGL dans lequel vous incarnez un monstre géant qui rase des villes pendant que l'armée tente de l'arrêter. Le jeu original a été écrit par Andrew Johnson (1994-1996) ; cette version 2004 est l'œuvre de Jaime Alemany.

La version 2004 apporte trois villes à détruire (Kasperville, Andyville et Garden-City), le son 3D avec OpenAL, la gestion de la fenêtre et du clavier avec GLUT et des textures au format TGA. Le jeu en réseau de la version d'origine n'y est plus disponible.

## Captures d'écran

| | |
|---|---|
| ![Menu du choix du monstre](captures/menu.jpg)<br>Le choix du monstre | ![Googelon et son rayon sous la neige](captures/rayon.jpg)<br>Googelon à Port-Vapeur, sous la neige |
| ![Arachna au centre de sa toile](captures/toile.jpg)<br>La toile d'Arachna immobilise les véhicules | ![Googelon face au héros géant](captures/boss.jpg)<br>Chaque ville a son boss |
| ![Googelon et Flutter dans la même ville](captures/deux-joueurs.jpg)<br>À deux sur le même clavier | |

Le jeu existe en deux versions : pour ordinateur, ci-dessous, et [pour le navigateur](#version-web).

Le dossier `website/` contient un site de présentation, avec d'autres captures : ouvrez `website/index.html` dans un navigateur. Pour y jouer aussi, `./build_website.sh --run` compile la version web (voir [INSTALL_WEB.md](INSTALL_WEB.md)), la met dans le site avec `make site`, vérifie qu'il est complet et le sert à http://127.0.0.1:8000/. La licence demande l'accord de l'auteur avant de mettre une version modifiée en ligne.

## Installation

Sous Ubuntu ou Debian :

```sh
sudo apt install build-essential libglu1-mesa-dev freeglut3-dev libopenal-dev libalut-dev
```

Compilation avec le script fourni, qui prépare en même temps la version Linux (`./battalion`) et la version web (`web/`) :

```sh
./buildBattalion.sh
```

| Option | Effet |
|---|---|
| `--linux` | Compile seulement la version Linux |
| `--web` | Compile seulement la version web |
| `--no-sound` | Version Linux sans le son (OpenAL et ALUT inutiles) ; la version web l'a toujours |
| `--spanish` | Démarre en espagnol |
| `--french` | Démarre en français |
| `--run` | Lance le jeu après la compilation ; avec `--web`, le sert sur <http://127.0.0.1:8000/> |
| `--clean` | Supprime les fichiers compilés, sans compiler : ceux des deux versions, ou d'une seule avec `--linux` ou `--web` |
| `--help` | Affiche l'aide |

Les options de compilation se combinent, par exemple `./buildBattalion.sh --no-sound --run`. Le script ne recompile que ce qui a changé et signale les bibliothèques manquantes. La version web demande des outils de plus ([INSTALL_WEB.md](INSTALL_WEB.md)) : s'ils manquent, il le dit et compile seulement la version Linux.

Le code source est dans `src/`, les données du jeu dans `battalion.data/`, et les outils qui préparent les villes, les sons et la page web dans `tools/`.

Vous pouvez aussi utiliser `make` directement (`make AUDIOLIB= AUDIODEF=` sans le son).

`tests/run.sh` vérifie le jeu en jouant des scénarios : voir [tests/README.md](tests/README.md).

Ce qui a été ajouté est dans [FEATURES.md](FEATURES.md), et les idées à venir dans [IMPROVEMENTS.md](IMPROVEMENTS.md).


## Lancement

Depuis la racine du dépôt :

```sh
./battalion
./battalion -f 1024x768:32    # plein écran
```

## Version web

Le jeu se compile aussi pour le navigateur, avec [Emscripten](https://emscripten.org) et [gl4es](https://github.com/ptitSeb/gl4es).

### Installer les outils

Une seule fois, dans un dossier à part (environ 2 Go) :

```sh
sudo apt install git cmake make python3 ffmpeg
mkdir -p ~/battalion-web && cd ~/battalion-web

git clone --depth 1 https://github.com/emscripten-core/emsdk.git
./emsdk/emsdk install latest
./emsdk/emsdk activate latest
source emsdk/emsdk_env.sh

git clone --depth 1 https://github.com/ptitSeb/gl4es.git
cd gl4es
emcmake cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DNOX11=ON -DNOEGL=ON -DSTATICLIB=ON
cmake --build build -j4
```

[INSTALL_WEB.md](INSTALL_WEB.md) détaille ces étapes, avec un programme d'essai et les problèmes courants.

### Compiler

Depuis la racine du dépôt :

```sh
source ~/battalion-web/emsdk/emsdk_env.sh    # dans chaque nouveau terminal
make web
```

Le résultat est dans `web/`. `make` répond « Rien à faire » quand il est déjà à jour ; `make webclean` l'efface. Si gl4es est ailleurs, ajoutez `GL4ES=/chemin/vers/gl4es`.

### Jouer

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

Ouvrez <http://127.0.0.1:8000/>, et non le fichier `web/index.html` directement. `Ctrl+C` arrête le serveur.

Le menu et les commandes sont ceux de la section suivante, avec ces différences :

- le son commence à la première touche ou au premier clic ;
- il s'installe comme une application, et marche ensuite sans connexion ;
- sur un téléphone ou une tablette, un stick et des boutons apparaissent sur l'image ;
- les scores, les réglages, la campagne et votre ville sont gardés par le navigateur, à part de ceux de la version pour ordinateur : le bouton en forme de disquette les exporte et les importe ;
- le score d'une partie en cours est perdu si vous fermez la page ;
- `Échap` ramène au menu mais ne quitte pas le jeu : fermez l'onglet ;
- le bouton en haut à gauche, ou `F11`, passe en plein écran.

La licence interdit de mettre cette version en ligne sans l'accord de l'auteur : voir [Licence](#licence).

## Comment jouer

Le guide complet (monstres, ennemis, score, conseils) se trouve dans [HOW_TO_PLAY.md](HOW_TO_PLAY.md).

Le jeu démarre en mode démonstration. Appuyez sur `Espace` pour afficher le menu, puis choisissez votre monstre :

| Touche | Monstre |
|---|---|
| `6` | Googelon |
| `7` | Techs |
| `8` | The Vapour |
| `9` | Flutter |
| `0` | Mekagon |
| `5` | Arachna |
| `4` | Vermis |
| `3` | Florax |
| `K` | Kraken |
| `H` | Hydrax |
| `G` | Kongar |
| `L` | Morphax |
| `J` | Medusar |
| `N` | Granitor |

Détruisez tous les bâtiments d'une ville, puis le MechaG géant, pour passer à la suivante. Se déplacer et attaquer consomme de l'énergie, qui se régénère peu à peu ; à zéro, votre monstre meurt. Le jeu démarre dans la langue du système. Dans le menu, `O` ouvre les options (langue, volume, détail, mini-carte…), `E` règle la difficulté, `V` la ville de départ, `B` le mode (campagne, survie, ville du jour, défis, défense ou ma ville, avec son éditeur) et `R` les touches.

### Commandes

| Touche | Action |
|---|---|
| Flèches haut / bas | Avancer / reculer |
| Flèches gauche / droite | Tourner |
| `X` | Attaquer |
| `C` | Attaque spéciale, quand sa jauge est pleine |
| `V` | Seconde attaque spéciale, après deux améliorations |
| `F` | Coup de queue, de griffes ou de poing, tout autour du monstre |
| `G` | Attraper un arbre ou un véhicule proche, puis le lancer |
| `B` | Dévorer ce qui est attrapé, pour reprendre de l'énergie (pas les arbres) |
| `T` | Voler, avec Mekagon ; mettre ou enlever le Glove, avec Kongar |
| `Y` | Lancer une salve de missiles, avec Mekagon |
| `R` | Crier : les véhicules proches s'arrêtent 3 secondes, et la ville s'enfuit |
| `A` / `Z` | Incliner la tête |
| `1` / `2` / `3` / `4` | Vue monstre / aérienne / armée / carte |
| `I` `J` `K` `L` | Faire pivoter la vue aérienne |
| `Q` / `W` | Rapprocher / éloigner la carte |
| `N` | Afficher ou enlever la mini-carte |
| `D` | Changer le niveau de détail |
| `S` / `M` | Activer ou couper le son / la musique |
| `P` | Pause |
| `Échap` | Revenir au menu, quitter ou continuer |

## Configuration

| Variable d'environnement | Rôle |
|---|---|
| `BATTALIONDATADIR` | Dossier des données (par défaut `./battalion.data/`) ; les sons sont toujours lus dans `./battalion.data/` |
| `BATTALIONDATE` | Date de la ville du jour, par exemple `20261222` (par défaut, aujourd'hui) |
| `BATTALIONSCOREDIR` | Dossier des fichiers de scores `battalion_hiscore`, `battalion_survival` et `battalion_daily`, des campagnes sauvegardées `battalion_save`, `battalion_save2` et `battalion_save3`, des statistiques `battalion_stats` et de votre ville `battalion_city` (par défaut `~/.local/share/battalion/`, ou le dossier courant sous Windows) |
| `BATTALIONSCOREUNIQUE` | Si définie, ne garde que le meilleur score de chaque joueur |

Douze villes ont été ajoutées depuis la version 2004 : Port-Vapeur, un port avec ses jetées et ses entrepôts, Monstropolis, une métropole en damier, Volcania, une île volcanique, Base-Polaire, une station dans la neige, Neopolis, une ville de néon, Lacustria, sur pilotis, Sablonia, dans le désert, Luna-Park, un parc d'attractions, Grand-Large, un port où la mer monte et descend, Haute-Ville, des gratte-ciel reliés par des passerelles, Abyssia, au fond de la mer, et Megalopolis, qui réunit tous les bâtiments et toutes les infrastructures.

Le script `tools/makeCity.py` crée les fichiers d'une nouvelle ville, par exemple tirée au sort : `tools/makeCity.py random --number 5`.

Les réglages (son, musique, détail, difficulté, ville de départ, mode, mini-carte, langue et touches) sont enregistrés dans `~/.config/battalion/settings`, ou dans `$XDG_CONFIG_HOME/battalion/`.

La vitesse, la résistance et la portée des monstres et des véhicules se changent sans recompiler, dans `battalion.monsters` et `battalion.vehicles` du dossier `battalion.data/data/`. Chaque fichier explique ses colonnes ; une ligne fausse est signalée au lancement et ignorée.

Les villes sont décrites par des fichiers texte dans `battalion.data/data/`. Leur format est expliqué à la fin de chaque fichier.

## Licence

Battalion est Copyright © 1994-1996 Andrew Johnson, tous droits réservés. Le jeu est gratuit et peut être redistribué en entier à des fins non commerciales, avec sa notice de copyright. **Les versions modifiées ne peuvent pas être distribuées sans l'accord préalable de l'auteur.**

Le texte complet se trouve dans [README.txt](README.txt) ; les notes de la version 2004 sont dans [README_2004.txt](README_2004.txt).
