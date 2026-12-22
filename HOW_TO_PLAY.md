# Comment jouer à Battalion 2004

Vous êtes un monstre géant. Rasez la ville, survivez à l'armée et faites le meilleur score possible.

Pour compiler et lancer le jeu, voir [README.md](README.md).

## Commencer une partie

1. Le jeu démarre en mode démonstration : l'ordinateur joue tout seul.
2. Appuyez sur `Espace` pour afficher le choix du monstre.
3. Choisissez votre monstre avec `6`, `7`, `8` ou `9`. La partie commence aussitôt.

## But du jeu

Détruisez **tous les bâtiments** d'une ville pour passer à la suivante :

| Ville | Bâtiments |
|---|---|
| Kasperville | 57 |
| Andyville | 95 |
| Garden-City | 63 |

- Votre score et votre énergie sont conservés d'une ville à l'autre.
- Garden-City est la dernière ville : une fois rasée, la partie continue jusqu'à la mort de votre monstre.
- Quand l'énergie tombe à zéro, votre monstre meurt et la partie est finie.

## Commandes

### Monstre

| Touche | Action |
|---|---|
| `↑` / `↓` | Avancer / reculer |
| `←` / `→` | Tourner |
| `X` (maintenir) | Attaquer |
| `A` / `Z` | Lever / baisser la tête, pour viser |

### Vues

| Touche | Action |
|---|---|
| `1` | Vue du monstre |
| `2` | Vue aérienne (par défaut) |
| `3` | Vue de l'armée, depuis un véhicule ennemi |
| `4` | Carte vue de dessus |
| `I` `J` `K` `L` | Faire pivoter la vue aérienne |
| `Q` / `W` | Rapprocher / éloigner la carte |

### Options

| Touche | Action |
|---|---|
| `P` | Pause |
| `D` | Niveau de détail (vectoriel, bas, moyen, haut) |
| `S` / `M` | Son / musique |
| `Échap` | Quitter le jeu immédiatement |

La souris n'est pas utilisée.

## Énergie

La barre en haut à gauche va de 0 à 100. Elle est verte, passe au marron sous un tiers et au rouge sous 10.

L'énergie remonte toute seule, mais avancer, reculer et attaquer en consomment. Tourner est gratuit. Voici ce que chaque monstre gagne ou perd par seconde, environ :

| Monstre | Immobile | En marche | Attaque immobile | Attaque en marche |
|---|---|---|---|---|
| Googelon | +2,5 | 0 | −1,25 | −3,75 |
| Techs | +2,5 | 0 | +0,25 | −2,25 |
| The Vapour | +3,5 | +2,25 | +1 | −0,25 |
| Flutter | +2,5 | +1 | −1,25 | −2,75 |

## Les monstres

### Googelon (`6`)

Lance un rayon d'énergie continu à moyenne portée. Il est puissant mais coûteux : tirez par rafales courtes.

### Techs (`7`)

Tire des projectiles en ligne droite, avec la plus longue portée du jeu. C'est le plus lent des quatre, mais il peut tirer sans s'épuiser tant qu'il reste immobile.

### The Vapour (`8`)

Laisse une traînée de feu là où elle se trouve : il faut aller au contact de la cible. Rapide et économe, elle traverse les bâtiments, les arbres et les véhicules sans être bloquée.

### Flutter (`9`)

Vole et tire le même type de rayon que Googelon. Rapide, elle survole les maisons, les lacs et les collines, mais les arbres et les hauts bâtiments l'arrêtent. Elle ne peut pas écraser les véhicules au sol.

## Les ennemis

De nouveaux véhicules arrivent toutes les 2,5 secondes environ, puis un peu plus vite. Les plus dangereux n'arrivent en renfort qu'après un certain temps, mais certaines villes en contiennent dès le départ.

| Ennemi | Attaque | Résistance | Renforts à partir de | Points |
|---|---|---|---|---|
| Char (*Tank*) | Obus | 1 | Début | 5 |
| Hélicoptère (*Helo*) | Roquettes | 1 | Début | 8 |
| Lance-roquettes (*Launcher*) | Roquettes à cadence rapide | 1 | Début | 10 |
| Char maser (*Maser*) | Rayon | 1 | 30 s | 15 |
| Chasseur (*Fighter*) | Salve de 4 missiles | 1 | 30 s | 20 |
| Bombardier (*Bomber*) | Chapelet de bombes | 1 | 40 s | 25 |
| MechaG | Roquettes et rayon | 50 | 50 s | 4 par coup |
| Hunter | Roquettes et rayon | 20 | 1 min 20 | 3 par coup |
| Héros (*Hero*) | Rayon ou rafale de projectiles | 100 | 2 min | 5 par coup |

- Chaque obus, roquette, missile ou bombe qui vous touche coûte **3 points d'énergie**. Les rayons vous drainent tant qu'ils durent.
- Toucher un véhicule l'écrase, mais coûte 0,75 point d'énergie.

### Monstres rivaux

Au bout de 5 minutes environ, puis toutes les 6 minutes, un monstre contrôlé par l'ordinateur peut apparaître. Il y en a trois au maximum à la fois. Leur barre d'énergie s'affiche sous la vôtre et ils commencent à 50. Les combattre ne rapporte aucun point.

## Score

Un bâtiment détruit rapporte **50 points**, bien plus qu'un véhicule.

Les trois meilleurs scores de chaque monstre sont enregistrés à la mort de votre monstre. **Quitter avec `Échap` en pleine partie fait perdre le score en cours.**

## Conseils

- **Donnez la priorité aux bâtiments** : ils rapportent le plus et font avancer la partie.
- **Alternez attaque et repos** : ne marchez pas en attaquant si votre énergie est basse.
- **Réglez la hauteur du tir** avec Googelon et Flutter : baissez la tête pour les cibles proches au sol, relevez-la pour les cibles lointaines et les avions.
- **Ne traînez pas** : plus la partie dure, plus les ennemis arrivent vite et visent juste.
- **Ne comptez pas sur un répit entre deux villes** : l'énergie n'est pas rechargée. Récupérez avant de détruire le dernier bâtiment.
- **Utilisez la carte** (`4`) pour retrouver les derniers bâtiments.
