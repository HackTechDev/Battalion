# Améliorations

Idées d'amélioration de Battalion 2004 et état d'avancement. Une case cochée correspond à un point terminé.

## Corrections

- [x] **1. Écran de victoire** : après la dernière ville, la partie continue sans fin. Afficher une victoire et enregistrer le score.
- [x] **2. Score perdu en quittant** : enregistrer le score quand on quitte avec `Échap`.
- [x] **3. Scores hors du dépôt** : les stocker par défaut dans `~/.local/share/battalion/`, pour que `battalion_hiscore` ne soit plus modifié par git.
- [x] **4. Image déformée** : la perspective est calculée pour une fenêtre carrée, donc l'image s'étire en 4:3 ou en 16:9.

## Jouabilité

- [x] **5. Récupération entre les villes** : rendre de l'énergie et donner un bonus de points.
- [x] **6. Compteur de bâtiments restants** : l'afficher pendant la partie, et plus seulement en mode `DEBUG`.
- [x] **7. Niveaux de difficulté** : jouer sur la fréquence, la cadence de tir et la précision des ennemis.
- [x] **8. Points pour les monstres rivaux** : les combattre ne rapporte rien.
- [ ] **9. Souris et manette** : l'ancien code de la souris est encore là, en commentaire.
- [x] **17. Attaque spéciale** : une par monstre, avec une jauge qui se remplit en détruisant.
- [x] **18. Bonus à ramasser** : énergie, vitesse ou bouclier temporaire, laissés par les bâtiments détruits.
- [x] **19. Combos** : les destructions enchaînées multiplient les points.
- [x] **20. Boss de fin de ville** : un ennemi géant à battre une fois la ville rasée.
- [x] **21. Mode survie** : une ville sans fin, des vagues de plus en plus dures et un classement à part.
- [x] **22. Choix de la ville de départ** : parmi celles déjà atteintes.
- [x] **23. The Vapour contre les rivaux** : son feu ne peut pas les blesser, donc elle ne gagne jamais ces points.
- [x] **33. Deux joueurs** : sur le même clavier, en duel ou en coopération.
- [x] **34. Évolution du monstre** : une amélioration à choisir entre deux villes (énergie, vitesse, portée, jauge).
- [x] **35. Boss variés** : un boss différent dans chaque ville.
- [x] **36. Objectifs secondaires** : finir une ville vite ou sans trop de dégâts, avec une médaille à la clé.
- [x] **37. Attraper et lancer** : saisir un véhicule ou un arbre et le jeter sur une cible.
- [x] **38. Attaque de mêlée** : coup de queue ou de griffes, sans coût d'énergie.
- [x] **51. Climat actif** : la pluie éteint les incendies, la neige ralentit les véhicules, la nuit réduit la portée de vue de l'armée.
- [x] **52. Armée qui s'adapte** : elle choisit ses véhicules selon le monstre et la façon de jouer.
- [x] **53. Niveau d'alerte** : il monte avec les dégâts, fait venir des renforts plus lourds, et redescend quand le monstre se cache.
- [x] **54. Base militaire** : les renforts arrivent tant qu'elle est debout ; la raser donne un répit.
- [x] **55. Terrain destructible** : cratères, routes coupées et ponts qui s'effondrent.
- [x] **56. Nager et plonger** : se cacher et récupérer dans l'eau, où patrouillent des navires.
- [x] **57. Deuxième attaque spéciale** : une par monstre, débloquée par l'évolution.
- [x] **60. Défis** : des missions courtes avec une contrainte, comme gagner sans tirer ou battre trois boss à la suite.
- [ ] **71. Rayons qui se percutent** : quand deux monstres se tirent dessus, un duel de touches décide lequel repousse l'autre.
- [ ] **72. Mode rage** : sous 15 d'énergie, quelques secondes de force et de vitesse, une fois par ville.
- [ ] **73. Escalader les tours** : grimper sur un grand immeuble pour attraper les hélicoptères, au risque qu'il s'effondre.
- [ ] **74. Tourelles et boucliers** : des défenses fixes, et des quartiers protégés tant que leur générateur est debout.
- [ ] **75. Carte de campagne** : choisir la ville suivante entre deux chemins, l'un plus facile, l'autre mieux récompensé.
- [ ] **76. Défendre la ville** : un mode inversé, où le joueur place les véhicules de l'armée contre un monstre de l'ordinateur.
- [ ] **77. Monstre allié** : un compagnon dirigé par l'ordinateur, pour jouer en équipe tout seul.
- [ ] **78. Points faibles des boss** : viser la tête, les roues ou le réacteur blesse davantage et désactive une arme.

## Contenu

- [x] **10. Nouvelles villes** : de simples fichiers texte dans `battalion.data/data/`, sans code à modifier.
- [x] **11. Version française** : ajouter un bloc dans `language.h` et les lettres accentuées dans la police.
- [x] **16. Nouveau monstre** : Mekagon, un robot géant avec un rayon et des missiles (touche `0`).
- [x] **39. Civils et circulation** : des voitures et des passants qui fuient, des trains.
- [x] **40. Réactions en chaîne** : les réservoirs et les centrales explosent et endommagent leurs voisins.
- [x] **41. Bâtiments abîmés** : plusieurs états visibles avant l'effondrement.
- [x] **42. Nouveau monstre** : une araignée géante.
- [x] **43. Ville du jour** : une ville tirée au sort à partir de la date, la même pour tous.
- [x] **58. Évolution visible** : le monstre grandit, change de couleur, gagne des pointes ou des plaques.
- [x] **59. Nouveau monstre** : un ver géant qui passe sous terre, ou un gorille qui grimpe aux tours.
- [ ] **61. Succès et statistiques** : bâtiments rasés, trains déraillés, monstre préféré.
- [ ] **62. Éditeur de ville** : poser routes et bâtiments à la souris, dans le jeu.
- [ ] **63. Trois nouvelles villes** : île volcanique, base polaire, ville futuriste.
- [ ] **79. Catastrophes** : séisme, tornade ou éruption, qui frappent la ville, l'armée et le monstre.
- [ ] **80. Nouveau monstre** : une plante géante qui s'enracine, étend ses lianes et repousse.
- [ ] **81. Couleurs à débloquer** : des apparences gagnées avec les médailles et les défis.
- [ ] **82. Journal télévisé** : entre deux villes, une dépêche humoristique raconte ce que le joueur vient de faire.

## Image et confort

- [x] **24. Mini-carte** : les bâtiments restants et les ennemis, dans un coin de l'écran.
- [x] **25. Heure et météo** : nuit, coucher de soleil, pluie ou neige selon la ville.
- [x] **26. Destruction plus spectaculaire** : fumée, débris et tremblement de l'écran.
- [x] **27. Animation des bras** : Googelon et Mekagon les bougent en marchant et en attaquant.
- [x] **28. Réglages mémorisés** : son, musique, détail et difficulté.
- [x] **29. Touches configurables** : les touches actuelles ont été pensées pour un clavier QWERTY.
- [x] **44. Lumières de nuit** : fenêtres éclairées, phares et incendies qui éclairent autour d'eux.
- [x] **45. Sons propres à chaque monstre** : cris, pas, attaques spéciales, bonus et boss.
- [x] **46. Réglage du volume** : séparé pour les sons et la musique.
- [x] **47. Choix de la langue dans le menu** : au lieu de recompiler.
- [x] **48. Tutoriel** : quelques messages pendant la première partie.
- [ ] **64. Écran partagé à deux** : une vue par joueur, pour supprimer la limite de 8 pas.
- [ ] **65. Ralenti et caméra spéciale** : à la chute d'un boss ou d'une grande tour.
- [ ] **66. Ombres portées et reflets** : reflets sur l'eau.
- [ ] **67. Capture d'écran** : une touche enregistre l'image.
- [ ] **68. Accessibilité** : couleurs pour daltoniens, textes plus grands, tremblements réglables.
- [ ] **83. Revoir la partie** : enregistrer les touches et le tirage au sort, puis rejouer la partie avec une caméra libre.
- [ ] **84. Musique qui suit l'action** : plus calme quand le monstre se cache, plus tendue avec l'alerte et les boss.
- [ ] **85. Immeubles qui basculent** : ils tombent du côté opposé au coup et écrasent ce qui s'y trouve.

## Technique

- [x] **12. Prototypes manquants** : les ajouter pour se passer de `-std=gnu89` et laisser le compilateur repérer les vrais bugs.
- [ ] **13. Compilation automatique sur GitHub** : vérifier les versions avec et sans son à chaque push.
- [x] **14. Animation plus fluide** : le jeu est limité à 25 images par seconde et sa vitesse en dépend. Séparer la simulation de l'affichage.
- [ ] **15. Jeu en réseau** : à réécrire, car `net.c` n'est pas dans le dépôt.
- [x] **30. Tests automatiques** : ajouter au dépôt un banc d'essai qui joue des scénarios et vérifie leur résultat.
- [x] **31. Générateur de villes** : ajouter au dépôt le script qui a créé Port-Vapeur et Monstropolis.
- [ ] **32. Installation facile** : paquet `.deb` ou AppImage. La licence demande l'accord de l'auteur pour distribuer une version modifiée.
- [x] **49. Sauvegarde de la partie** : reprendre une campagne avec son score et son énergie.
- [x] **50. Découper `main.c`** : il dépasse 6 000 lignes.
- [x] **69. Équilibrage mesuré** : des parties automatiques comparent le score et la survie des six monstres.
- [ ] **70. Tests plus rapides** : regrouper les scénarios courts.
- [ ] **86. Dépendances des en-têtes** : les faire suivre par le Makefile, pour ne plus avoir à lancer `make clean` après la modification d'un `.h`.
- [ ] **87. Monstres et véhicules dans des fichiers de réglages** : vitesse, résistance et armes modifiables sans recompiler.
- [ ] **88. Affichage moderne** : passer du pipeline fixe à OpenGL 3, pour des ombres et des lumières réelles.
