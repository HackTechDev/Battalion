# Améliorations

Idées d'amélioration de Battalion 2004. Ce qui est déjà fait est dans [FEATURES.md](FEATURES.md) : un point terminé y est déplacé, et les numéros ne resservent pas. Le prochain est le 138.

## Monstres et combat

- **113. Le Kraken** : un neuvième monstre, à l'aise dans l'eau, qui lance ses tentacules depuis les lacs et noie les navires, mais lent sur la terre.
- **114. Attaques combinées à deux** : en équipe, deux attaques spéciales lancées en même temps se renforcent.
- **115. Esquive** : un bond rapide sur le côté, avec un temps de recharge, pour éviter un obus ou un missile.
- **116. Blessures visibles** : un monstre affaibli boite, fume ou perd des écailles.
- **117. Se servir du décor** : arracher un pylône pour frapper, ou faire rouler un réservoir vers une base.

## Villes et armée

- **118. Trois nouvelles villes** : une ville sur pilotis, une cité dans le désert avec tempêtes de sable, un parc d'attractions avec grande roue.
- **119. Jour qui avance** : la partie commence l'après-midi et finit de nuit, avec les effets du climat déjà en place.
- **120. Réseau électrique** : détruire la centrale éteint un quartier, ses tourelles et ses néons.
- **121. Incendies qui se propagent** : le feu passe d'un arbre ou d'un immeuble à l'autre selon le vent, et des pompiers l'éteignent.
- **122. Nouveaux véhicules** : un train blindé, un dirigeable lance-filets, un camion leurre.
- **123. Un général adverse** : il a un nom, commente la partie à la radio et change de tactique d'une ville à l'autre.

## Modes de jeu

- **124. Mode chrono** : raser une ville le plus vite possible, avec un fantôme de son record pour chaque ville.
- **125. Capture de quartiers** : à deux ou contre l'ordinateur, chaque bâtiment détruit prend la couleur de son monstre, et le plus grand territoire gagne.
- **126. Suite de boss** : tous les boss à la file, avec une seule barre d'énergie.
- **127. Défi de la semaine** : une ville et des modificateurs tirés de la date, avec un classement à part.
- **128. Campagne dessinée** : enchaîner ses cinq villes de l'éditeur, avec une histoire de quelques lignes.
- **129. Mode tranquille** : sans armée ni limite, pour les plus jeunes ou pour se détendre.

## Image, son et confort

- **130. Mode photo** : figer la partie, tourner la caméra, choisir l'heure et un filtre, puis enregistrer.
- **131. Exporter la rediffusion** : dans un fichier à envoyer, ou en vidéo dans la version web.
- **132. Commentateur** : des phrases de radio affichées pendant l'action.
- **133. Vibrations** de la manette et du téléphone, aux chutes d'immeubles et aux coups reçus.
- **134. Glossaire en jeu** : les véhicules et les boss rencontrés, avec leur point faible une fois découvert.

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
