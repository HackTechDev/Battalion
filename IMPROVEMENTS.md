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
- [ ] **17. Attaque spéciale** : une par monstre, avec une jauge qui se remplit en détruisant.
- [ ] **18. Bonus à ramasser** : énergie, vitesse ou bouclier temporaire, laissés par les bâtiments détruits.
- [ ] **19. Combos** : les destructions enchaînées multiplient les points.
- [ ] **20. Boss de fin de ville** : un ennemi géant à battre une fois la ville rasée.
- [ ] **21. Mode survie** : une ville sans fin, des vagues de plus en plus dures et un classement à part.
- [ ] **22. Choix de la ville de départ** : parmi celles déjà atteintes.
- [ ] **23. The Vapour contre les rivaux** : son feu ne peut pas les blesser, donc elle ne gagne jamais ces points.

## Contenu

- [x] **10. Nouvelles villes** : de simples fichiers texte dans `battalion.data/data/`, sans code à modifier.
- [x] **11. Version française** : ajouter un bloc dans `language.h` et les lettres accentuées dans la police.
- [x] **16. Nouveau monstre** : Mekagon, un robot géant avec un rayon et des missiles (touche `0`).

## Image et confort

- [ ] **24. Mini-carte** : les bâtiments restants et les ennemis, dans un coin de l'écran.
- [ ] **25. Heure et météo** : nuit, coucher de soleil, pluie ou neige selon la ville.
- [ ] **26. Destruction plus spectaculaire** : fumée, débris et tremblement de l'écran.
- [ ] **27. Animation des bras** : Googelon et Mekagon les bougent en marchant et en attaquant.
- [ ] **28. Réglages mémorisés** : son, musique, détail et difficulté.
- [ ] **29. Touches configurables** : les touches actuelles ont été pensées pour un clavier QWERTY.

## Technique

- [x] **12. Prototypes manquants** : les ajouter pour se passer de `-std=gnu89` et laisser le compilateur repérer les vrais bugs.
- [ ] **13. Compilation automatique sur GitHub** : vérifier les versions avec et sans son à chaque push.
- [x] **14. Animation plus fluide** : le jeu est limité à 25 images par seconde et sa vitesse en dépend. Séparer la simulation de l'affichage.
- [ ] **15. Jeu en réseau** : à réécrire, car `net.c` n'est pas dans le dépôt.
- [x] **30. Tests automatiques** : ajouter au dépôt un banc d'essai qui joue des scénarios et vérifie leur résultat.
- [ ] **31. Générateur de villes** : ajouter au dépôt le script qui a créé Port-Vapeur et Monstropolis.
- [ ] **32. Installation facile** : paquet `.deb` ou AppImage. La licence demande l'accord de l'auteur pour distribuer une version modifiée.
