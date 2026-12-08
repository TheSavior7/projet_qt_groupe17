# État des lieux après l'intégration (8 décembre)

Avant de commencer le lot 1, j'ai rassemblé sur une seule branche le travail
poussé par chacun, pour avoir une version qui compile et sur laquelle tout le
monde peut repartir.

## Ce qui a été rassemblé

Les trois branches, dans leur dernière version :

- feat/transaction (lot 2), jusqu'au commit c4bc9c3 du 8/12
- lot3-comptes (lot 3), jusqu'au commit 88265db du 7/12
- feat/budgets-categories-suivi-plafond (lot 4), jusqu'au commit 81cd355 du 30/11

Elles ont été fusionnées avec git merge, pas recopiées : l'historique et les
auteurs de chaque commit sont conservés. Il n'y a eu aucun conflit. Le fichier
compte.h, présent dans les lots 2 et 3, était identique des deux côtés.

Compilation testée avec Qt 5.12.12, kit MinGW 7.3 64 bits : aucune erreur,
aucun avertissement. L'application se lance et affiche l'écran des comptes.

## Les erreurs rencontrées et ce qui a été corrigé

1. qt_widget.pro déclarait typecompte.cpp, qui n'existe pas (TypeCompte est un
   enum, il n'a qu'un .h). qmake s'arrêtait là. La ligne a été retirée.

2. Les fichiers du lot 4 étaient à la racine du dépôt et non dans qt_widget/.
   Ils n'étaient donc jamais compilés. Ils ont été déplacés avec git mv
   (l'historique les suit).

3. Ces fichiers n'étaient pas déclarés dans le .pro. Les 4 .cpp et 7 .h ont
   été ajoutés.

4. Le lot 4 inclut FiltreTransaction.h et IAgregateurTransactions.h, qui ont
   été supprimés de la branche le 30/11. Ils ont été remis à l'identique depuis
   le commit 3927aeb. Ils sont provisoires : le lot 1 les remplace.

5. Le lot 4 utilise std::optional, qui n'existe pas en C++11. Le projet passe
   en C++17 (CONFIG += c++17), supporté par le MinGW fourni avec Qt 5.12.

Aucune ligne de code des lots n'a été modifiée. Seuls le .pro et
l'emplacement des fichiers ont changé.

## Ce qui compile mais ne fonctionne pas encore

- Aucune base de données n'est ouverte. Les lots 2 et 3 gardent tout en
  mémoire (QList), donc les données disparaissent à la fermeture. Les requêtes
  du lot 4 n'ont pas de base sur laquelle s'exécuter. C'est le lot 1.
- Impossible d'enregistrer une transaction : GestionnaireTransaction vérifie
  que le compte existe en comparant les id, mais GestionCompte n'attribue
  jamais d'id (tous les comptes gardent -1). La base réglera ça avec
  l'AUTOINCREMENT.
- Les écrans du lot 4 (BudgetsWidget, CategoriesWidget) sont compilés mais pas
  encore placés dans les pages Budgets et Catégories de la fenêtre principale.
- Le lot 2 n'a pas encore d'écran (saisie, liste, recherche).
- La colonne "Solde actuel" de l'écran des comptes affiche le solde initial.

## Écarts avec ce qu'on avait figé en réunion

- Budget porte dateDebut et dateFin (lot 4), alors qu'on avait décidé un
  budget mensuel sans dates, le mois et l'année étant passés au calcul.
- Categorie.type est une chaîne "revenu" / "depense" (lot 4), alors que le
  schéma prévoit un entier, comme TypeTransaction.
- Le lot 4 cherche une table transactions, le schéma dit transaction_
  (transaction est un mot réservé en SQL).
- Transaction utilise libelle, le sujet et le schéma disent description.
- La suppression d'un compte ne vérifie pas s'il a des transactions
  (décision 5 : refuser).
- Nommage : GestionCompte, GestionnaireTransaction, GestionnaireBudgets. On
  avait dit Gestionnaire suivi du nom au singulier.

Ces points seront repris une fois le lot 1 poussé, puisque les entités et le
schéma viennent de lui.

## Organisation du dépôt

- qt_widget.pro.user est versionné : il contient les chemins de la machine de
  son auteur et crée un conflit à chaque pull. Il sera retiré avec l'ajout
  d'un .gitignore (lot 1).
- Plusieurs fichiers ont été envoyés par l'interface web de GitHub. Pour la
  suite, mieux vaut passer par git en local, une branche par lot, et fusionner
  dans main quand la branche compile.

## Suite

1. Lot 1 sur sa propre branche : entités, TypeCompte, FiltreTransaction,
   BaseDeDonnees (création des tables, catégories par défaut,
   réinitialisation).
2. Rebrancher les lots 2, 3 et 4 sur la base.
3. Rendu le 11 décembre à 23h59.
