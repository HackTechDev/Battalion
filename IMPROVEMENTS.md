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

## Contenu

- [x] **10. Nouvelles villes** : de simples fichiers texte dans `battalion.data/data/`, sans code à modifier.
- [x] **11. Version française** : ajouter un bloc dans `language.h` et les lettres accentuées dans la police.
- [x] **16. Nouveau monstre** : Mekagon, un robot géant avec un rayon et des missiles (touche `0`).

## Technique

- [x] **12. Prototypes manquants** : les ajouter pour se passer de `-std=gnu89` et laisser le compilateur repérer les vrais bugs.
- [ ] **13. Compilation automatique sur GitHub** : vérifier les versions avec et sans son à chaque push.
- [x] **14. Animation plus fluide** : le jeu est limité à 25 images par seconde et sa vitesse en dépend. Séparer la simulation de l'affichage.
- [ ] **15. Jeu en réseau** : à réécrire, car `net.c` n'est pas dans le dépôt.
