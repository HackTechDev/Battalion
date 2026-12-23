# Tests automatiques

```sh
tests/run.sh                # tous les scénarios, avec et sans le son
tests/run.sh campaign       # un seul scénario
tests/run.sh --keep views   # garde les journaux et les images
```

Le script compile le jeu avec la détection des erreurs mémoire (AddressSanitizer), puis joue chaque fichier de `scenarios/` sur un écran virtuel (`sudo apt install xvfb`). Il échoue au moindre avertissement de compilation, à la moindre erreur mémoire ou à la première vérification fausse.

Le banc `bench.c` remplace l'horloge et le tirage au sort du jeu : un scénario donne toujours le même résultat et se joue plus vite que le temps réel.

## Écrire un scénario

Une commande par ligne, précédée du pas de simulation (40 ms) où elle s'exécute. Les autres lignes sont des commentaires.

| Commande | Effet |
|---|---|
| `press k`, `release k` | Touche : un caractère, `space`, `enter`, `escape`, `tab`, `backspace`, `left`, `right`, `up`, `down` ou `f2` |
| `check variable op nombre` | Vérifie une variable, avec `=`, `!=`, `<` ou `>` |
| `set variable nombre` | Change une variable |
| `leave` | Termine la partie et revient au menu |
| `show variable` | L'écrit dans le résultat |
| `city n` | Charge une ville, la première étant 0 |
| `raze` | Détruit tous les bâtiments |
| `build forme x z` | Ajoute un bâtiment |
| `tree x z`, `tank type x z` | Ajoute un arbre, ou un véhicule immobile |
| `army type x z` | Ajoute un véhicule qui attaque |
| `base x z` | Déplace la base militaire |
| `water n` | Creuse un lac carré de n × n cases autour du monstre |
| `evolve n` | Donne au monstre n améliorations, une de chaque sorte |
| `bomb n` | Fait exploser une voiture (0), un passant (1) ou le train (2) |
| `second énergie` | Change l'énergie du second joueur |
| `hit forme force` | Frappe tous les bâtiments de cette forme, comme le joueur |
| `item type x z` | Pose un bonus : 0 énergie, 1 vitesse, 2 bouclier |
| `bot 1` | Confie le monstre à un joueur simulé, qui va d'un immeuble à l'autre et se défend ; rien n'est alors dessiné |
| `fillpower` | Remplit la jauge de l'attaque spéciale |
| `points type` | Compte des points, comme si le joueur venait de détruire une cible |
| `bringcow x z` | Déplace le monde pour amener en x, z la vache la plus proche |
| `tovolcano x z` | Déplace le monde pour amener le volcan en x, z |
| `egg`, `hatch n`, `baby énergie` | Pose un œuf, le vieillit de n pas, ou donne un petit |
| `missile` | L'armée prépare un missile (radar : forme 49) |
| `mission n` | Donne une mission : train (1), immeuble (2), chasse (3), vaches (4), combo (5) |
| `disaster n` | Déclenche un séisme (1), une tornade (2) ou une éruption (3) |
| `boss x z`, `killboss` | Déplace le boss, ou le détruit |
| `rival monstre x z` | Ajoute un monstre rival immobile |
| `shell x z` | Tire un obus de ce point vers le joueur |
| `temper n` | Caractère du dernier rival : hardi (1), craintif (2), allié (3) |
| `weaken énergie` | Change l'énergie du dernier rival |
| `window largeur hauteur` | Change la taille de la fenêtre |
| `picture nom` | Enregistre l'image dans `nom.ppm` |
| `speed n` | Nombre de pas par image, de 1 à 5 (4 au départ) |
| `mouse x y` | Déplace la souris de x pixels vers la droite et y vers le bas |
| `click bouton x y`, `up bouton` | Appuie (0 gauche, 1 milieu, 2 droit, 3 et 4 molette) en x, y, en millièmes de la fenêtre, puis relâche |
| `pad boutons x y` | État de la manette : un bit par bouton, manche de -1000 à 1000 |
| `bring forme x z` | Déplace le monde pour amener en x, z le premier bâtiment de cette forme |
| `roads 1` | Le scénario choisit lui-même sa route sur la carte de campagne (sinon, la route calme est prise aussitôt) |
| `bringhill x z` | Déplace le monde pour amener en x, z le sommet d'une colline |
| `bringmountain x z`, `bringdam x z`, `bringperched x z`, `bringbus x z`, `bringmonument x z`, `bringmetro x z`, `bringstation x z` | Le même, pour la montagne, le barrage, le monument, le métro, une de ses stations, un véhicule posté ou un de ceux qui évacuent |
| `special sorte x z` | Ajoute un véhicule particulier, dans l'ordre de `enum special` (robot 4, garde 5, mécanicien 6, éclaireur 7, général 8) |
| `notanks`, `still`, `wound n` | Enlève les véhicules, immobilise le dernier, ou blesse ceux qui sont proches |
| `strikekind sorte n` | Frappe n fois les véhicules de cette sorte |
| `chief`, `bringsite x z`, `work n` | Appelle le général ; amène le chantier du robot, ou avance ses travaux de n % |
| `trap sorte x z` | Pose un piège : mine (1), filet (2) ou fosse (3) |
| `noitems` | Enlève les bonus, posés ou pris |
| `comeback n` | Le jeu démarre après n jours d'absence |
| `heat n` | L'alerte monte comme pour n bâtiments détruits |
| `medal ville n` | La médaille déjà gagnée dans une ville |
| `togate d` | Le joueur, à cette distance de sa prochaine porte ; `togate2` : le second, sur la sienne |
| `bringsummit x z` | Le sommet du mode « roi de la colline » à cette place |
| `watch` | Suit le dernier véhicule arrivé : `check watcheddistance` |
| `secondhill` | Pose le second joueur au sommet d'une colline |
| `bringboss x z` | Déplace le monde pour amener le boss en x, z |
| `provoke` | Les rivaux se tournent vers le joueur et lui tirent dessus |
| `tv 1`, `tv 2 n` | Montre le journal télévisé (sinon il est passé aussitôt), ou le reportage n |
| `cursor x z` | Place le curseur du mode défense |
| `commander n` | Un joueur simulé achète l'armée du mode défense (1), sans rien dessiner (2) ; avec 3, rien n'est dessiné ni acheté |
| `end` | Termine le scénario |

Les variables sont déclarées au début de `bench.c` et dans `bench_extra.h`. Un dossier `<scénario>.d` est copié dans le dossier personnel du jeu avant de le lancer.

## Mesurer l'équilibre des monstres

```sh
tests/balance.sh            # 12 parties par monstre, de 10 minutes de jeu au plus
tests/balance.sh 30 600 201 # 30 parties, avec les tirages au sort 201 à 230
```

Le joueur simulé de `bot.h` joue la même campagne avec chaque monstre, et un tableau donne la moyenne des points, des immeubles et de la survie. La colonne `+/-` est l'erreur type sur les points : un écart plus petit ne veut rien dire. Il joue moins bien qu'une personne et suit la même tactique avec tous ; il sert à comparer les monstres entre eux, pas à juger la difficulté du jeu.

Florax (point 80) a été mesuré à part, sur 12 parties (tirages 601 à 612) : 19528 points, quand les sept autres vont de 11715 (La Vapeur) à 27367 (Mekagon).

La Vapeur (point 89) souffle depuis des flammes devant elle : 22073 points sur les mêmes tirages, contre 27820 pour Googelon.

Le Kraken (point 113) a obtenu 16500 points sur dix parties (tirages 801 à 810). Sur les quatre premières seulement, il en a 17501, contre 25551 pour Googelon, 23853 pour Florax et 17150 pour Arachna : le joueur simulé ne cherche pas l'eau.

Les résistances et les vitesses se règlent dans `battalion.data/data/battalion.monsters` et `src/tuning.c`, qui doivent rester identiques. Après un réglage, vérifiez-le avec d'autres tirages que ceux qui ont servi à le trouver.

Résultats du 22 décembre 2026, en points, sur 30 parties : avant l'équilibrage, après (tirages 201 à 230), puis avec les points 51 à 60 de `FEATURES.md` et de nouvelles résistances (tirages 601 à 630) :

| Monstre | Avant | Après | Points 51 à 60 |
|---|---|---|---|
| Googelon | 1290 | 5263 | 11759 |
| La Vapeur | 176 | 6941 | 9867 |
| Techs | 1166 | 4954 | 10846 |
| Flutter | 9528 | 7863 | 11645 |
| Mekagon | 658 | 6031 | 12395 |
| Arachna | 6106 | 5220 | 12307 |
| Vermis | | | 9699 |

## Version web

```sh
make web
tests/web/run.sh --install   # la première fois : télécharge Playwright et son navigateur
tests/web/run.sh             # tous les essais
tests/web/run.sh saves pad   # quelques-uns
```

`web/web.js` joue la page dans Chromium, sans l'afficher, et vérifie l'image, les styles visuels, le clavier, la souris, les sauvegardes, leur export, le lien d'une ville, le son, la musique décompressée, la manette et les doigts (simulés), le plein écran et le jeu sans connexion. Il lit l'état du jeu avec `webState()` (`web.c`), dont l'ordre doit rester celui de la liste `state`. Il faut Node.js.
