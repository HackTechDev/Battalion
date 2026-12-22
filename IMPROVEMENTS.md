# Améliorations

Idées d'amélioration de Battalion 2004. Ce qui est déjà fait est dans [FEATURES.md](FEATURES.md) : un point terminé y est déplacé, et les numéros ne resservent pas. Le prochain est le 113.

## Contenu

- **79. Catastrophes** : séisme, tornade ou éruption, qui frappent la ville, l'armée et le monstre.
- **89. Renforcer La Vapeur** : dans les parties simulées, elle marque environ 11 700 points, contre 17 000 à 27 000 pour les autres monstres.
- **90. Éruption du volcan de Volcania** : des roches et des coulées de lave, à l'approche du monstre ou quand un tir l'atteint.
- **91. Combat de monstres** : une arène sans armée, en trois manches, contre un ami ou l'ordinateur.
- **92. Missions secondaires** : un objectif surprise pendant une ville, comme arrêter le train ou épargner le temple.
- **93. Un œuf à protéger** : l'armée le cherche, et le petit qui en sort combat aux côtés du monstre.
- **94. Super-arme de l'armée** : à cinq étoiles d'alerte, un compte à rebours annonce une frappe ; il faut détruire son radar ou plonger.
- **95. Plusieurs villes dessinées** : cinq emplacements avec un nom, au lieu d'une seule ville.
- **96. Partager une ville** : un menu pour importer le fichier d'une ville dessinée par quelqu'un d'autre.
- **97. Éditeur plus complet** : annuler, ponts, tourelles, générateurs et choix du boss.
- **98. Boss des nouvelles villes** : un golem de lave, un brise-glace et un robot de néon.
- **107. Repas du monstre** : dévorer un véhicule ou du bétail attrapé rend de l'énergie, au lieu de seulement le lancer.
- **108. Ville qui se reconstruit** : en survie, des grues relèvent les immeubles si on les laisse travailler.
- **109. Cri du monstre** : une touche fait fuir les passants et immobilise un instant les véhicules proches, puis se recharge.
- **110. Modificateurs de partie** : gravité faible, armée géante ou monstre minuscule, à débloquer avec les succès et sans classement.
- **111. Fantôme de la ville du jour** : la position de la meilleure partie s'affiche pendant que l'on rejoue la même ville.

## Image et confort

- **64. Écran partagé à deux** : une vue par joueur, pour supprimer la limite de 8 pas.
- **65. Ralenti et caméra spéciale** : à la chute d'un boss ou d'une grande tour.
- **66. Ombres portées et reflets** : reflets sur l'eau.
- **67. Capture d'écran** : une touche enregistre l'image.
- **68. Accessibilité** : couleurs pour daltoniens, textes plus grands, tremblements réglables.
- **83. Revoir la partie** : enregistrer les touches et le tirage au sort, puis rejouer la partie avec une caméra libre.
- **84. Musique qui suit l'action** : plus calme quand le monstre se cache, plus tendue avec l'alerte et les boss.
- **85. Immeubles qui basculent** : ils tombent du côté opposé au coup et écrasent ce qui s'y trouve.
- **99. Fiche des monstres** : dans le menu, vitesse, résistance, portée et attaques du monstre choisi.
- **112. Difficulté adaptée** : après plusieurs échecs dans une même ville, un coup de pouce est proposé, que l'on peut refuser.

## Version web

- **101. Commandes tactiles** : un stick et des boutons à l'écran, pour jouer sur téléphone ou tablette.
- **102. Jouer hors connexion** : la page s'installe comme une application et marche sans Internet.
- **103. Ville par un lien** : une ville dessinée tient dans une adresse à envoyer à un ami (voir aussi le point 96).
- **104. Exporter et importer ses sauvegardes** : pour passer d'un navigateur à l'autre, ou du navigateur à l'ordinateur.
- **105. Page plus légère** : compresser la musique, qui pèse 3,8 Mo sur les 6,4 Mo de la page.
- **106. Tests de la version web** : vérifier dans un navigateur l'affichage, le son, les sauvegardes et la manette.

## Technique

- **13. Compilation automatique sur GitHub** : vérifier les versions avec et sans son à chaque push.
- **15. Jeu en réseau** : à réécrire, car `net.c` n'est pas dans le dépôt.
- **32. Installation facile** : paquet `.deb` ou AppImage. La licence demande l'accord de l'auteur pour distribuer une version modifiée.
- **70. Tests plus rapides** : regrouper les scénarios courts.
- **86. Dépendances des en-têtes** : les faire suivre par le Makefile, pour ne plus avoir à lancer `make clean` après la modification d'un `.h`.
- **87. Monstres et véhicules dans des fichiers de réglages** : vitesse, résistance et armes modifiables sans recompiler.
- **88. Affichage moderne** : passer du pipeline fixe à OpenGL 3, pour des ombres et des lumières réelles.
- **100. Équilibre surveillé** : un test échoue si un monstre s'écarte trop de la moyenne.
