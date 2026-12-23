# Améliorations

Idées d'amélioration de Battalion 2004. Ce qui est déjà fait est dans [FEATURES.md](FEATURES.md) : un point terminé y est déplacé, et les numéros ne resservent pas. Le prochain est le 155.

## Monstres et combat

- **138. Un monstre qui se transforme** : une chenille lente qui tisse un cocon, puis un papillon géant aux ailes de poudre.
- **139. Prises entre monstres** : saisir un rival, le soulever et le jeter sur un immeuble.
- **140. Armes arrachées** : prendre le canon d'une tourelle ou l'antenne d'un radar, et s'en servir quelques coups.
- **141. Mutation** : avaler les déchets d'une centrale change une attaque jusqu'à la fin de la ville, avec un défaut en échange.

## Villes et armée

- **142. Métro** : des rames sous les rues, que l'on éventre en marchant dessus, et par où arrivent des renforts.
- **143. Barrage** : le briser inonde la vallée et change le terrain pour tout le monde.
- **144. Évacuation** : des bus et des hélicoptères emmènent les habitants ; les laisser partir calme l'alerte, les arrêter rapporte des points.
- **145. Villes qui se souviennent** : revenir dans une ville rasée la montre en chantier, mieux défendue.

## Modes de jeu

- **146. Campagne de l'armée** : la défense, avec un budget, des recherches et un monstre différent à chaque ville.
- **147. Expédition** : villes et améliorations tirées au sort, une seule vie, un parcours nouveau à chaque partie.
- **148. Golf de destruction** : raser un quartier en un minimum de coups.

## Image, son et confort

- **149. Album** : les photos et les meilleurs moments rangés par ville, à revoir dans le jeu.
- **150. Musique par monstre** : un thème court pour chacun, mêlé à la musique de tension.
- **151. Accessibilité** : couleurs pour daltoniens, textes plus grands, jeu à une main, moins de secousses et d'éclairs.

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
- **152. Éditeur de monstres** : régler vitesse, énergie et couleurs dans le jeu, plutôt que dans `battalion.monsters`.
- **153. Tests ciblés** : ne rejouer que les scénarios touchés par une modification, et la suite complète avant de pousser.
