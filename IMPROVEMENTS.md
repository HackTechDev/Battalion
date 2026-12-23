# Améliorations

Idées d'amélioration de Battalion 2004. Ce qui est déjà fait est dans [FEATURES.md](FEATURES.md) : un point terminé y est déplacé, et les numéros ne resservent pas. Le prochain est le 216.

## Monstres et combat

- **200. Glacius** : un colosse de glace. Son souffle gèle les véhicules, qu'un coup brise ensuite, et l'eau devient un pont sous ses pas. Il fond près des incendies.
- **201. Réactions entre éléments** : l'eau conduit l'électricité, le feu fait fondre la neige, le vent attise les flammes. Chaque monstre y gagne de nouvelles combinaisons.
- **202. Ennemi juré** : un rival qui survit revient plus tard dans la campagne, avec ses cicatrices, plus fort et rancunier.
- **203. Morceaux de boss** : chaque boss vaincu laisse une pièce à porter (canon, blindage, antenne), une seule à la fois.

## Villes et armée

- **204. Parc préhistorique** : une ville dont les enclos cèdent ; ses créatures attaquent tout le monde.
- **205. Ville sous la mer** : des dômes à percer, qui se remplissent d'eau, et des déplacements plus lents.
- **206. Ponts suspendus et autoroutes surélevées** : on passe dessous, on les fait tomber sur les convois.
- **207. Train blindé géant** : un boss mobile qui fait le tour de la ville, à détruire wagon par wagon.
- **208. Population qui choisit son camp** : selon les actes du joueur, les habitants fuient, jettent des pierres, ou l'acclament et sabotent l'armée.

## Modes de jeu

- **209. Escorte** : guider un petit monstre à travers la ville jusqu'à la mer.
- **210. Infiltration** : traverser la ville de nuit sans se faire repérer par les projecteurs.
- **211. Puzzle de destruction** : une ville figée et trois coups pour tout raser par réactions en chaîne.

## Image, son et confort

- **212. Éditeur de monstre** : assembler tête, corps, bras et queue de monstres différents, avec un partage par lien.
- **213. Cinématique d'arrivée** : quelques secondes propres à chaque monstre (sortie de l'eau, chute du ciel, éveil sous la terre), que l'on peut passer.

## Technique

- **13. Compilation automatique sur GitHub** : vérifier les versions avec et sans son à chaque push.
- **15. Jeu en réseau** : à réécrire, car `net.c` n'est pas dans le dépôt.
- **32. Installation facile** : paquet `.deb` ou AppImage. La licence demande l'accord de l'auteur pour distribuer une version modifiée.
- **70. Tests plus rapides** : regrouper les scénarios courts.
- **88. Affichage moderne** : passer du pipeline fixe à OpenGL 3, pour des ombres et des lumières réelles.
- **100. Équilibre surveillé** : un test échoue si un monstre s'écarte trop de la moyenne.
- **135. Qualité automatique** : baisser le détail et les ombres quand l'affichage ralentit, surtout sur téléphone.
- **136. Essais dans Firefox et Safari** : étendre les essais de la version web à d'autres navigateurs.
- **137. Rediffusions comme tests** : garder quelques parties enregistrées, et signaler toute modification qui change leur déroulement.
- **153. Tests ciblés** : ne rejouer que les scénarios touchés par une modification, et la suite complète avant de pousser.
- **174. Équilibre des nouveautés** : mesurer l'effet des collines et du vol de Mekagon, puis régler l'énergie qu'ils coûtent.
- **214. Tests des menus par le nom** : les scénarios choisissent une option par son nom et non par sa position, pour qu'une nouvelle ligne n'en fausse aucun.
- **215. Mesure de fluidité** : un essai signale une ville ou un effet devenu trop lent.
