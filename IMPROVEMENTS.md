# Améliorations

Idées d'amélioration de Battalion 2004. Ce qui est déjà fait est dans [FEATURES.md](FEATURES.md) : un point terminé y est déplacé, et les numéros ne resservent pas. Le prochain est le 199.

## Monstres et combat

- **175. Monstre méduse** : il flotte, électrise le métal et prend le contrôle des chars qu'il touche.
- **176. Monstre de pierre** : lent, il ramasse les ruines pour grossir et perd des morceaux quand on le frappe.
- **177. Fusion** : à deux, deux monstres abîmés deviennent un géant pendant 20 secondes, l'un marche et l'autre attaque.
- **178. Bouclier de fortune** : tenir un pan d'immeuble devant soi pour arrêter les obus.
- **179. Coup de grâce** : une prise finale, filmée de près, contre un boss presque vaincu.

## Villes

- **180. Ville portuaire** : cargos, grues à conteneurs et sous-marins.
- **181. Ville verticale** : gratte-ciel reliés par des passerelles, où l'on passe d'un toit à l'autre.
- **182. Marées** : l'eau monte et descend, et ouvre ou ferme des passages.
- **183. Aéroport** : des avions décollent, on peut les attraper ou bloquer la piste.
- **184. Intérieurs visibles** : étages, meubles et lumières apparaissent quand une façade tombe.

## Armée

- **185. Robot piloté** : l'armée construit son propre géant pendant la ville ; détruire le chantier l'en empêche.
- **186. Pièges** : mines, filets et fosses, visibles si l'on regarde bien.
- **187. Unités qui coopèrent** : un char protège, un autre répare, un hélicoptère éclaire la cible.
- **188. Général en personne** : il vient sur le terrain ; le vaincre change la tactique de la ville suivante.

## Modes de jeu

- **189. Histoire** : une dizaine de chapitres, avec des dialogues à la radio et deux fins.
- **190. Gènes** : de l'expédition, on rapporte des gènes qui débloquent des départs différents.
- **191. Cache-cache** : un monstre se cache dans la ville, l'autre joueur le cherche avec l'armée.
- **192. Entraînement** : une salle avec des cibles, les dégâts affichés et les enchaînements à réussir.
- **193. Tournoi** : huit monstres, un tableau, à plusieurs sur le même clavier.

## Image, son et confort

- **194. Styles visuels** : bande dessinée, vieux film ou néon, pendant toute la partie.
- **195. Traces durables** : pas dans la neige et le sable, suie sur les murs.
- **196. Animations de repos** : chaque monstre bâille, se gratte ou joue avec une voiture.
- **197. Résumé en images** : à la fin, les moments de l'album défilent avec le score.
- **198. Aide à la reprise** : après une longue absence, un rappel des touches et de la partie en cours.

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
