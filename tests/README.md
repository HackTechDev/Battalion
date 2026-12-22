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
| `press k`, `release k` | Touche : un caractère, `space`, `enter`, `escape`, `left`, `right`, `up` ou `down` |
| `check variable op nombre` | Vérifie une variable, avec `=`, `!=`, `<` ou `>` |
| `set variable nombre` | Change une variable |
| `show variable` | L'écrit dans le résultat |
| `city n` | Charge une ville, la première étant 0 |
| `raze` | Détruit tous les bâtiments |
| `build forme x z` | Ajoute un bâtiment |
| `tree x z`, `tank type x z` | Ajoute un arbre, ou un véhicule immobile |
| `bomb n` | Fait exploser une voiture (0), un passant (1) ou le train (2) |
| `second énergie` | Change l'énergie du second joueur |
| `hit forme force` | Frappe tous les bâtiments de cette forme, comme le joueur |
| `item type x z` | Pose un bonus : 0 énergie, 1 vitesse, 2 bouclier |
| `fillpower` | Remplit la jauge de l'attaque spéciale |
| `points type` | Compte des points, comme si le joueur venait de détruire une cible |
| `boss x z`, `killboss` | Déplace le boss, ou le détruit |
| `rival monstre x z` | Ajoute un monstre rival immobile |
| `window largeur hauteur` | Change la taille de la fenêtre |
| `picture nom` | Enregistre l'image dans `nom.ppm` |
| `speed n` | Nombre de pas par image, de 1 à 5 (4 au départ) |
| `end` | Termine le scénario |

Les variables sont déclarées au début de `bench.c` et dans `bench_extra.h`. Un dossier `<scénario>.d` est copié dans le dossier personnel du jeu avant de le lancer.
