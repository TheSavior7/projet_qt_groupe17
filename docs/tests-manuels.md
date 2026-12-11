# Tests manuels de l'interface

Ce fichier décrit, écran par écran, les gestes à faire à la souris et ce qui doit se
passer. Cochez chaque case quand le résultat attendu est bien obtenu. Si un test échoue,
notez à côté ce qui s'est affiché à la place.

Les tests se suivent : les données créées dans une partie servent aux suivantes. Faites-les
dans l'ordre, en une ou plusieurs séances.

Durée estimée : 2 h 15.

## 0. Préparation

- [ ] **0.1** Ouvrir `qt_widget/qt_widget.pro` dans Qt Creator, choisir le kit
  Desktop Qt 5.12.12 MinGW (32 ou 64 bits), compiler (Ctrl+B).
  *Attendu :* aucune erreur ; aucun avertissement dans le panneau Problèmes.
- [ ] **0.2** Partir d'une base vide. Si l'application a déjà été lancée, fermer
  l'application puis renommer le fichier `%APPDATA%\Cashflood\cashflood.db` en
  `cashflood-sauvegarde.db` (taper `%APPDATA%\Cashflood` dans la barre d'adresse de
  l'Explorateur).
- [ ] **0.3** Lancer l'application (Ctrl+R).
  *Attendu :* l'écran d'ouverture s'affiche environ trois secondes : le nom Ca$hfl00d
  s'inscrit dans une pastille, qui s'ouvre sur le tableau de bord. Celui-ci affiche le message
  Bienvenue sur Ca$hfl00d avec les boutons Créer un compte et Essayer avec des données
  d'exemple (ne pas cliquer ce dernier ici). Le fichier `cashflood.db` a été recréé.

## 1. Navigation et apparence

- [ ] **1.1** Cliquer sur chaque entrée de la barre de gauche, de haut en bas.
  *Attendu :* huit écrans dans cet ordre : Tableau de bord, Comptes, Transactions,
  Échéances, Budgets, Objectifs, Bourse, Catégories ; puis Paramètres, seul en bas de la
  barre. L'entrée active est mise en évidence.
- [ ] **1.2** Appuyer sur Ctrl+1, puis Ctrl+2, jusqu'à Ctrl+9, puis Ctrl+virgule.
  *Attendu :* chaque raccourci ouvre l'écran correspondant ; Ctrl+9 et Ctrl+virgule ouvrent
  les Paramètres.
- [ ] **1.3** Survoler une entrée de la barre.
  *Attendu :* une bulle indique son raccourci.
- [ ] **1.4** Paramètres, onglet Personnalisation : cliquer sur l'aperçu Nuit.
  *Attendu :* toute l'application passe en thème sombre, textes lisibles partout. Parcourir
  les écrans pour le vérifier.
- [ ] **1.5** Fermer l'application et la relancer.
  *Attendu :* elle s'ouvre en thème Nuit (le choix est retenu). Revenir au thème Ca$hfl00d.
- [ ] **1.6** Agrandir puis réduire la fenêtre.
  *Attendu :* les écrans s'adaptent, rien n'est coupé ni superposé.

## 2. Catégories (K1 à K5)

- [ ] **2.1** Ouvrir l'écran Catégories.
  *Attendu :* 14 catégories par défaut (10 dépenses, 4 revenus) et, en gris, Virement émis et
  Virement reçu marquées réservées aux virements.
- [ ] **2.2** Choisir Virement reçu.
  *Attendu :* les boutons Modifier et Supprimer sont inactifs ; survoler la ligne affiche une bulle qui explique pourquoi.
- [ ] **2.3** Créer une catégorie : nom `Cadeaux`, type Dépense, une couleur, cliquer Ajouter.
  *Attendu :* elle apparaît dans la liste avec sa couleur et 0 transaction.
- [ ] **2.4** Essayer de créer une seconde catégorie `Cadeaux`.
  *Attendu :* refus avec un message (le nom existe déjà).
- [ ] **2.5** Essayer de créer une catégorie au nom vide.
  *Attendu :* refus.
- [ ] **2.6** Choisir `Cadeaux`, changer son nom en `Cadeaux et fêtes`, cliquer Modifier.
  *Attendu :* le nom change dans la liste.
- [ ] **2.7** Créer une catégorie `À supprimer`, la choisir, cliquer Supprimer, confirmer.
  *Attendu :* une confirmation est demandée, puis la catégorie disparaît.

## 3. Comptes (C1 à C5)

- [ ] **3.1** Ouvrir l'écran Comptes.
  *Attendu :* la liste est vide, un message invite à créer un compte.
- [ ] **3.2** Cliquer Nouveau compte et créer `MTN Mobile Money`, type Mobile Money, solde
  initial 50 000.
  *Attendu :* le compte apparaît avec solde initial et solde actuel à 50 000 F CFA ;
  le patrimoine total vaut 50 000 F CFA.
- [ ] **3.3** Avec Ctrl+N, créer `Espèces` (Espèces, 20 000), puis `Livret épargne`
  (Épargne, 100 000), puis `Ancien compte` (Autre, 0).
  *Attendu :* quatre comptes ; patrimoine total 170 000 F CFA.
- [ ] **3.4** Essayer de créer un compte au nom vide.
  *Attendu :* refus, le compte n'est pas créé.
- [ ] **3.5** Choisir `Espèces`, cliquer Modifier, mettre le solde initial à 25 000.
  *Attendu :* le solde de Espèces et le patrimoine (175 000) sont mis à jour.
- [ ] **3.6** Double-cliquer sur une ligne.
  *Attendu :* la fenêtre de modification s'ouvre. Annuler.
- [ ] **3.7** Choisir `Livret épargne`, cliquer Monter.
  *Attendu :* il passe au-dessus de Espèces. Cliquer Descendre le remet en place.
- [ ] **3.8** Fermer et relancer l'application.
  *Attendu :* l'ordre des comptes est conservé.
- [ ] **3.9** Choisir `Ancien compte` (sans transaction), cliquer Supprimer, confirmer.
  *Attendu :* il disparaît. Le recréer (Autre, 0) pour la suite.

## 4. Transactions (T1 à T5)

- [ ] **4.1** Ouvrir l'écran Transactions.
  *Attendu :* liste vide, message Ajoutez la première avec le bouton Nouvelle transaction.
- [ ] **4.2** Cliquer Nouvelle transaction : Revenu, 150 000, date du 1er du mois,
  compte MTN Mobile Money, description `Salaire`, catégorie Salaire. Enregistrer.
  *Attendu :* la ligne apparaît en vert avec + 150 000 F CFA.
- [ ] **4.3** Ctrl+N : Dépense, 40 000, date du jour, MTN Mobile Money, description `Loyer`,
  catégorie Logement. Enregistrer.
  *Attendu :* la ligne apparaît avec - 40 000 F CFA.
- [ ] **4.4** Ctrl+N : Dépense, 8 000, Espèces, description `Courses au marché`,
  catégorie Alimentation. Enregistrer.
- [ ] **4.5** Ctrl+N : Dépense, commencer à taper `lo` dans la description.
  *Attendu :* la liste de complétion propose Loyer. Choisir Loyer.
  *Attendu :* la catégorie Logement est choisie toute seule. Annuler.
- [ ] **4.6** Ctrl+N : Dépense, choisir d'abord la catégorie Loisirs, puis taper la
  description `Loyer`.
  *Attendu :* la catégorie reste Loisirs (un choix fait à la main n'est pas remplacé). Annuler.
- [ ] **4.7** Ctrl+N : laisser le montant à 0.
  *Attendu :* le bouton Enregistrer reste inactif. Annuler.
- [ ] **4.8** Ctrl+N : vérifier la liste des catégories.
  *Attendu :* Virement émis et Virement reçu n'y figurent pas. Annuler.
- [ ] **4.9** Ouvrir l'écran Comptes.
  *Attendu :* MTN Mobile Money : solde actuel 160 000 (50 000 + 150 000 - 40 000), 2
  transactions. Espèces : 17 000, 1 transaction.
- [ ] **4.10** Revenir à Transactions, double-cliquer sur la ligne Courses au marché, changer
  le montant en 9 500, Enregistrer.
  *Attendu :* le montant change dans la liste et le solde de Espèces passe à 15 500.
- [ ] **4.11** Ajouter quelques transactions de plus (au moins 6), sur plusieurs comptes,
  catégories et dates, dont deux du mois précédent.

### Filtres (T4)

- [ ] **4.12** Taper `loy` dans Rechercher dans les descriptions.
  *Attendu :* seule la ligne Loyer reste. Les totaux du bas portent sur cette ligne.
- [ ] **4.13** Effacer la recherche, choisir le type Dépense.
  *Attendu :* seules les dépenses restent.
- [ ] **4.14** Choisir un compte, puis une catégorie.
  *Attendu :* les filtres se combinent.
- [ ] **4.15** Régler la période (Du, au) sur le mois précédent.
  *Attendu :* seules les transactions de ce mois restent.
- [ ] **4.16** Saisir un montant minimum, puis un maximum.
  *Attendu :* seules les lignes dans l'intervalle restent.
- [ ] **4.17** Combiner des filtres qui ne donnent rien.
  *Attendu :* message Aucune transaction ne correspond à ces filtres. Essayez d'en retirer un.
- [ ] **4.18** Cliquer Effacer les filtres.
  *Attendu :* toute la liste revient.

### Suppression (T3)

- [ ] **4.19** Choisir une transaction, cliquer Supprimer.
  *Attendu :* une confirmation ; Annuler la garde.
- [ ] **4.20** Choisir la même, appuyer sur Suppr, confirmer.
  *Attendu :* elle disparaît, le solde du compte est mis à jour dans l'écran Comptes.

## 5. Virements (V1)

- [ ] **5.1** Écran Comptes, choisir MTN Mobile Money, cliquer Virement.
  *Attendu :* la fenêtre s'ouvre avec MTN Mobile Money dans Depuis ; les soldes des comptes
  sont affichés.
- [ ] **5.2** Choisir le même compte dans Vers.
  *Attendu :* refus avec le message Choisissez deux comptes différents.
- [ ] **5.3** Vers : Livret épargne, montant 30 000, description `Épargne du mois`, Faire le
  virement.
  *Attendu :* MTN Mobile Money perd 30 000, Livret épargne gagne 30 000, le patrimoine total
  ne change pas.
- [ ] **5.4** Écran Transactions.
  *Attendu :* deux lignes Épargne du mois, catégories Virement émis et Virement reçu ;
  une bulle les signale comme virement ; elles ne comptent pas dans les totaux du bas.
- [ ] **5.5** Double-cliquer sur l'une des deux.
  *Attendu :* un message explique qu'un virement ne se modifie pas.
- [ ] **5.6** Supprimer l'une des deux.
  *Attendu :* la confirmation dit que les deux moitiés partent ; après confirmation, les deux
  lignes disparaissent et les soldes reviennent à leur valeur d'avant. Refaire le virement
  pour la suite.
- [ ] **5.7** Tableau de bord.
  *Attendu :* les dépenses du mois n'incluent pas les 30 000 du virement.

## 6. Archivage (A1) et suppression protégée (C3)

- [ ] **6.1** Ajouter une transaction sur `Ancien compte` (Revenu, 5 000).
- [ ] **6.2** Écran Comptes, choisir Ancien compte, cliquer Supprimer.
  *Attendu :* refus expliquant que le compte porte des transactions, avec un bouton
  Archiver le compte.
- [ ] **6.3** Cliquer Archiver le compte.
  *Attendu :* comme son solde n'est pas nul, une confirmation est demandée ; après accord, le
  compte disparaît de la liste. La carte du patrimoine indique "4 comptes, dont 1 archivé" et
  le patrimoine total ne change pas.
- [ ] **6.4** Cocher Afficher les comptes archivés.
  *Attendu :* Ancien compte réapparaît en gris, suivi de (archivé) ; le bouton Archiver devient
  Désarchiver pour cette ligne.
- [ ] **6.5** Ouvrir Nouvelle transaction.
  *Attendu :* Ancien compte n'est pas proposé. Annuler.
- [ ] **6.6** Écran Transactions, filtre Compte.
  *Attendu :* Ancien compte y figure (pour consulter son historique).
- [ ] **6.7** Écran Comptes, choisir Ancien compte (case cochée), cliquer Désarchiver.
  *Attendu :* il redevient normal et réapparaît à la saisie.

## 7. Ses transactions

- [ ] **7.1** Écran Comptes, choisir Espèces, cliquer Ses transactions.
  *Attendu :* l'écran Transactions s'ouvre filtré sur Espèces.

## 8. Budgets (B1 à B5)

- [ ] **8.1** Écran Budgets, formulaire Nouveau budget : nom `Vie courante`, plafond 20 000,
  cocher Alimentation et Transport, Créer.
  *Attendu :* le budget apparaît avec le plafond, la somme dépensée ce mois en Alimentation et
  Transport, et une barre de progression.
- [ ] **8.2** Vérifier la liste des catégories à cocher.
  *Attendu :* les catégories de virement n'y sont pas.
- [ ] **8.3** Essayer de créer un budget sans catégorie cochée, ou avec un plafond à 0.
  *Attendu :* refus.
- [ ] **8.4** Ajouter des dépenses Alimentation jusqu'à dépasser 16 000 (80 %) dans le mois.
  *Attendu :* la barre passe à l'orange.
- [ ] **8.5** Dépasser 20 000.
  *Attendu :* la barre passe au rouge ; au tableau de bord, Budgets en dépassement vaut 1.
- [ ] **8.6** Changer le mois en haut de l'écran Budgets.
  *Attendu :* la consommation est celle du mois choisi.
- [ ] **8.7** Modifier le plafond à 50 000.
  *Attendu :* la barre redevient normale.
- [ ] **8.8** Créer un budget `Essai`, le supprimer, confirmer.
  *Attendu :* il disparaît.
- [ ] **8.9** Écran Catégories, essayer de supprimer Alimentation.
  *Attendu :* refus (utilisée par des transactions et par un budget).

## 9. Total d'une catégorie (K5)

- [ ] **9.1** Écran Catégories, choisir Alimentation, régler Du et au sur le mois en cours,
  cliquer Calculer.
  *Attendu :* le total correspond à la somme des dépenses Alimentation du mois (à comparer
  avec l'écran Transactions filtré sur cette catégorie et cette période).
- [ ] **9.2** Vérifier la colonne du nombre de transactions.
  *Attendu :* elle correspond au filtre de l'écran Transactions.

## 10. Échéances (E1 à E5)

- [ ] **10.1** Écran Échéances, Nouvelle échéance : Dépense, 15 000, description
  `Abonnement internet`, MTN Mobile Money, Communication, Chaque mois, prochaine date
  dans 10 jours. Enregistrer.
  *Attendu :* elle apparaît dans la liste ; la ligne du total mensuel en tient compte.
- [ ] **10.2** Tableau de bord, carte À venir (bas de page).
  *Attendu :* Abonnement internet apparaît avec sa date.
- [ ] **10.3** Créer une échéance `Test rattrapage`, Dépense, 1 000, Espèces, Chaque semaine,
  prochaine date il y a 15 jours.
- [ ] **10.4** Fermer et relancer l'application.
  *Attendu :* un message indique que des transactions ont été ajoutées par vos échéances ;
  l'écran Transactions montre 3 lignes Test rattrapage (il y a 15 jours, il y a 8 jours, il y
  a 1 jour) ; la prochaine date de l'échéance est dans 6 jours.
- [ ] **10.5** Relancer une seconde fois.
  *Attendu :* aucune nouvelle transaction, pas de message.
- [ ] **10.6** Choisir Test rattrapage, cliquer Suspendre.
  *Attendu :* la ligne porte la mention (suspendue), sa date affiche Suspendue et le bouton devient Reprendre.
- [ ] **10.7** Double-cliquer sur une échéance, changer le montant, Enregistrer.
  *Attendu :* le montant change.
- [ ] **10.8** Supprimer Test rattrapage (Suppr), confirmer.
  *Attendu :* l'échéance disparaît, mais les 3 transactions déjà créées restent.

### Dépenses qui reviennent (E4, E5)

- [ ] **10.9** Saisir une dépense `Abonnement télé`, 5 000, dans chacun des trois derniers mois
  (même description, même montant).
- [ ] **10.10** Revenir à l'écran Échéances.
  *Attendu :* la carte Dépenses qui reviennent propose Abonnement télé.
- [ ] **10.11** Cliquer En faire une échéance.
  *Attendu :* le formulaire s'ouvre prérempli (description, montant, compte, catégorie).
  Enregistrer : Abonnement télé disparaît de la carte et apparaît dans la liste.
- [ ] **10.12** Saisir trois dépenses `Marché` de 5 000, 9 000 et 14 000 sur trois mois.
  *Attendu :* Marché n'est pas proposé (montants trop variables).

## 11. Objectifs (O1 à O4)

- [ ] **11.1** Écran Objectifs, Nouvel objectif : nom `Épargne de précaution`, montant visé
  300 000, date dans 10 mois, compte suivi Livret épargne. Enregistrer.
  *Attendu :* la ligne montre le pourcentage atteint (solde du livret divisé par 300 000), le
  temps restant et la somme à mettre de côté chaque mois.
- [ ] **11.2** Faire un virement de 20 000 vers Livret épargne, revenir à Objectifs.
  *Attendu :* le pourcentage a augmenté et la somme par mois a baissé.
- [ ] **11.3** Modifier l'objectif (double-clic), changer la date. Puis le supprimer.
  *Attendu :* les changements sont pris en compte ; la suppression demande confirmation.
- [ ] **11.4** Simulateur : capital 100 000, chaque mois 0, rendement 0 %, inflation 0 %,
  durée 5 ans.
  *Attendu :* sur le compte à la fin : 100 000 F CFA.
- [ ] **11.5** Rendement 10 %, durée 1 an.
  *Attendu :* 110 000 F CFA (le taux mensuel est choisi pour que douze mois redonnent 10 % sur l'année).
- [ ] **11.6** Capital 0, chaque mois 1 000, rendement 0 %, durée 2 ans.
  *Attendu :* 24 000 F CFA.
- [ ] **11.7** Capital 100 000, chaque mois 0, rendement 5 %, inflation 5 %.
  *Attendu :* le rendement réel affiché est de 0 % par an ; la valeur en francs d'aujourd'hui
  reste proche de 100 000.
- [ ] **11.8** Changer une valeur au clavier.
  *Attendu :* le résultat se met à jour sans cliquer sur un bouton.

## 12. Tableau de bord (S3)

- [ ] **12.1** Ouvrir le tableau de bord.
  *Attendu :* patrimoine total identique à celui de l'écran Comptes ; revenus et dépenses du
  mois identiques aux totaux de l'écran Transactions filtré sur le mois (virements exclus).
- [ ] **12.2** Vérifier le taux d'épargne.
  *Attendu :* (revenus - dépenses) / revenus du mois, en pourcentage.
- [ ] **12.3** Cliquer la flèche du mois précédent, puis revenir.
  *Attendu :* tous les chiffres et graphiques changent de mois.
- [ ] **12.4** Survoler le graphique des six derniers mois et l'anneau des dépenses par
  catégorie.
  *Attendu :* valeurs cohérentes avec les transactions saisies ; les virements n'apparaissent
  pas dans l'anneau.
- [ ] **12.5** Cliquer Tout voir (dernières transactions).
  *Attendu :* l'écran Transactions s'ouvre.
- [ ] **12.6** Cliquer Gérer (budgets du mois).
  *Attendu :* l'écran Budgets s'ouvre.
- [ ] **12.7** Faire défiler jusqu'en bas.
  *Attendu :* la courbe Patrimoine sur douze mois (dernier point égal au patrimoine actuel) et
  la carte À venir avec les échéances des 30 prochains jours ; le bouton Échéances ouvre
  l'écran Échéances.

## 13. Rapport PDF (R1)

- [ ] **13.1** Tableau de bord, mois en cours, cliquer Rapport PDF, choisir un emplacement.
  *Attendu :* le PDF s'enregistre et s'ouvre dans le lecteur par défaut.
- [ ] **13.2** Parcourir le PDF.
  *Attendu :* 5 pages environ ; couverture Ca$hfl00d avec le mois ; pied de page "Page i sur n"
  sur chaque page ; chiffres identiques au tableau de bord.
- [ ] **13.3** Cliquer chaque entrée du sommaire.
  *Attendu :* le lecteur saute à la bonne section. Tester dans au moins deux lecteurs (Edge
  et Adobe Reader, par exemple).
- [ ] **13.4** Exporter le rapport d'un mois sans aucune transaction.
  *Attendu :* le PDF se crée sans erreur, avec des sections vides expliquées.

## 14. Échange CSV (X1 à X3)

- [ ] **14.1** Écran Transactions, filtrer sur le mois en cours, cliquer Exporter, enregistrer
  `export.csv`.
  *Attendu :* message de confirmation.
- [ ] **14.2** Ouvrir `export.csv` dans Excel ou LibreOffice.
  *Attendu :* colonnes Date, Description, Catégorie, Compte, Type, Montant bien séparées ;
  accents corrects ; seules les lignes filtrées sont présentes.
- [ ] **14.3** Cliquer Importer et choisir ce même fichier.
  *Attendu :* bilan : 0 importée, toutes en doublon.
- [ ] **14.4** Créer avec le Bloc-notes un fichier `essai.csv` (enregistrer en UTF-8) :

  ```
  Date;Description;Catégorie;Compte;Type;Montant
  2026-11-15;"Cadeau; anniversaire";Bijoux;Espèces;Dépense;7 500
  15/11/2026;Inconnu;Loisirs;Wave;Dépense;1000
  2026-11-16;Prime;Salaire;MTN Mobile Money;Revenu;20000,00
  xx;a;b;c;d;e
  ```

  L'importer.
  *Attendu :* bilan : 2 importées, 1 catégorie créée (Bijoux), 2 rejets détaillés (ligne 3
  compte inconnu Wave, ligne 5 illisible). La description "Cadeau; anniversaire" est entière.
- [ ] **14.5** Écran Catégories.
  *Attendu :* Bijoux existe.
- [ ] **14.6** Vider les filtres jusqu'à n'avoir aucune ligne affichée.
  *Attendu :* le bouton Exporter est inactif.

## 15. Réinitialisation (S2)

Faire d'abord la partie 21 (sauvegarde), qui a besoin des données saisies jusqu'ici.

- [ ] **15.1** Paramètres, onglet Données, cliquer Réinitialiser, puis Annuler.
  *Attendu :* rien n'est effacé.
- [ ] **15.2** Recommencer et cliquer Tout effacer.
  *Attendu :* plus aucun compte, transaction, budget, échéance, objectif ni position ; les 14
  catégories par défaut et les 2 catégories de virement sont là ; les cours de bourse sont
  toujours là ; le tableau de bord affiche le message de bienvenue.

## 16. Mise à jour d'une ancienne base (S1)

- [ ] **16.1** Fermer l'application. Remettre en place la base sauvegardée à l'étape 0.2
  (si elle vient d'une version d'avant les virements et l'archivage, c'est le meilleur test).
- [ ] **16.2** Relancer.
  *Attendu :* l'application s'ouvre sans erreur, toutes les anciennes données sont là, et les
  fonctions nouvelles (virement, archivage, échéances) marchent sur cette base.

## 17. Vérifications automatiques

- [ ] **17.1** Ouvrir `tests/verifications/verifications.pro` dans Qt Creator, même kit,
  compiler et lancer.
  *Attendu :* la console affiche 42 lignes OK et "42 vérifications, 0 échec(s)".
- [ ] **17.2** Ouvrir `tests/unitaires/unitaires.pro`, compiler et lancer.
  *Attendu :* la console se termine par "Totals: 26 passed, 0 failed".

## 18. Annuler et rétablir (T6)

- [ ] **18.1** Écran Transactions, supprimer une transaction et confirmer.
  *Attendu :* en bas de la fenêtre, le message Transaction supprimée porte un bouton Annuler.
- [ ] **18.2** Cliquer Annuler avant que le message disparaisse.
  *Attendu :* la transaction revient, avec le même montant, la même date et la même catégorie ;
  le solde du compte revient aussi.
- [ ] **18.3** Appuyer sur Ctrl+Y.
  *Attendu :* la transaction est de nouveau supprimée.
- [ ] **18.4** Ctrl+Z, puis Ctrl+Z encore.
  *Attendu :* la suppression est annulée, puis l'action d'avant (saisie ou modification) l'est
  aussi ; un message dit à chaque fois ce qui a été annulé.
- [ ] **18.5** Supprimer un virement, puis Ctrl+Z.
  *Attendu :* les deux moitiés reviennent, toujours liées.
- [ ] **18.6** Cliquer dans le champ de recherche, taper un mot, appuyer sur Ctrl+Z.
  *Attendu :* seul le texte du champ est annulé ; aucune transaction ne change.

## 19. Alerte de budget et calendrier (B6, E6)

- [ ] **19.1** Avec le budget Vie courante (partie 8), saisir une dépense Alimentation qui le
  fait dépasser.
  *Attendu :* avant d'enregistrer, la fenêtre indique le budget concerné, la somme déjà
  dépensée et le dépassement ; on peut revenir au montant ou confirmer.
- [ ] **19.2** Saisir une petite dépense qui ne dépasse rien.
  *Attendu :* aucune alerte.
- [ ] **19.3** Écran Échéances, cliquer Calendrier.
  *Attendu :* le mois en cours s'affiche ; chaque échéance est à sa date, en vert pour une
  entrée, en rouge pour une sortie ; le jour même est encadré ; les flèches changent de mois.
- [ ] **19.4** Cliquer Liste.
  *Attendu :* retour à la liste des échéances.

## 20. Bourse (P1 à P6)

- [ ] **20.1** Ouvrir l'écran Bourse.
  *Attendu :* huit titres à gauche, avec dernier cours et variation du jour ; en haut, la date
  du dernier cours connu et les taux du dollar et de l'euro.
- [ ] **20.2** Cliquer sur Apple, puis sur chaque bouton 1M, 6M, 1A, 5A, Tout.
  *Attendu :* le graphique en chandeliers change de période ; sur 5A et Tout les bougies sont
  plus larges (une par semaine) ; le pourcentage de la période change.
- [ ] **20.3** Survoler le graphique.
  *Attendu :* une bulle donne la date, l'ouverture, la clôture, le plus haut, le plus bas et la
  variation de la séance.
- [ ] **20.4** Décocher puis cocher Moyennes mobiles.
  *Attendu :* les deux courbes disparaissent puis reviennent.
- [ ] **20.5** Nouvelle position : Apple, quantité 2, une date d'achat en 2024.
  *Attendu :* le prix d'achat proposé est la clôture de ce jour-là ; le résumé donne le coût en
  F CFA. Enregistrer.
  *Attendu :* la position apparaît dans le Portefeuille avec sa valeur et sa plus-value ; la
  carte Valeur du portefeuille l'inclut ; un pointillé marque le prix de revient sur le
  graphique d'Apple.
- [ ] **20.6** Tableau de bord.
  *Attendu :* le patrimoine total a augmenté de la valeur du portefeuille.
- [ ] **20.7** Modifier la quantité de la position, puis la supprimer.
  *Attendu :* la valeur suit ; la suppression demande confirmation.
- [ ] **20.8** Importer des cours : créer un fichier `SONATEL.csv` avec l'en-tête
  `date;ouverture;haut;bas;cloture;volume` et deux lignes de cours, cliquer Importer des
  cours, choisir le fichier, garder le symbole SONATEL proposé, devise XOF.
  *Attendu :* le message 2 cours importés pour SONATEL ; le titre apparaît dans la liste et
  son graphique s'affiche.
- [ ] **20.9** Importer un fichier sans aucune ligne valide.
  *Attendu :* refus avec un message qui explique pourquoi.

## 21. Sauvegarde et restauration (G3 à G5)

- [ ] **21.1** Paramètres, onglet Données, Sauvegarder, enregistrer `essai-sauvegarde.db`
  sur le Bureau.
  *Attendu :* message de confirmation ; le fichier existe.
- [ ] **21.2** Créer un compte `Après sauvegarde`.
- [ ] **21.3** Restaurer, choisir `essai-sauvegarde.db`, confirmer.
  *Attendu :* le compte Après sauvegarde a disparu ; tout le reste est là.
- [ ] **21.4** Restaurer et choisir un fichier qui n'est pas une base (un `.txt` renommé).
  *Attendu :* refus avec un message ; les données ne changent pas.
- [ ] **21.5** Cliquer Ouvrir le dossier.
  *Attendu :* l'Explorateur s'ouvre sur le dossier de la base ; un sous-dossier de
  sauvegardes automatiques contient la copie faite avant la restauration.

## 22. Thèmes, animations, données d'exemple (G1, G2, G6)

- [ ] **22.1** Paramètres, Personnalisation : cliquer tour à tour sur les sept aperçus.
  *Attendu :* chaque thème s'applique aussitôt ; textes et chiffres restent lisibles ; le
  thème actif porte la mention Actif.
- [ ] **22.2** Décocher la case des animations, relancer l'application.
  *Attendu :* plus d'écran d'ouverture. Recocher.
- [ ] **22.3** Après la réinitialisation (partie 15), tableau de bord, cliquer Essayer avec des
  données d'exemple.
  *Attendu :* quatre comptes, six mois de transactions, trois budgets, des échéances, un
  objectif et trois positions en bourse.
- [ ] **22.4** Paramètres, Données.
  *Attendu :* le bouton Charger l'exemple est inactif (la base n'est plus vide).
- [ ] **22.5** Paramètres, À propos.
  *Attendu :* version, équipe, encadrant, origine des cours.

## 23. Version prête à lancer

- [ ] **23.1** Fermer Qt Creator. Dans l'Explorateur, ouvrir `executable/Cashflood/` et
  double-cliquer sur `Cashflood.exe`.
  *Attendu :* l'application s'ouvre sans message d'erreur sur une bibliothèque manquante, avec
  les mêmes données que la version lancée depuis Qt Creator.

## Bilan

| Partie | Résultat | Remarques |
|---|---|---|
| 0. Préparation | | |
| 1. Navigation et apparence | | |
| 2. Catégories | | |
| 3. Comptes | | |
| 4. Transactions | | |
| 5. Virements | | |
| 6. Archivage | | |
| 7. Ses transactions | | |
| 8. Budgets | | |
| 9. Total d'une catégorie | | |
| 10. Échéances | | |
| 11. Objectifs | | |
| 12. Tableau de bord | | |
| 13. Rapport PDF | | |
| 14. Échange CSV | | |
| 15. Réinitialisation | | |
| 16. Ancienne base | | |
| 17. Vérifications automatiques | | |
| 18. Annuler et rétablir | | |
| 19. Alerte de budget et calendrier | | |
| 20. Bourse | | |
| 21. Sauvegarde et restauration | | |
| 22. Thèmes, animations, exemple | | |
| 23. Version prête à lancer | | |
