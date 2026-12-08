# Interface et branchement sur la base

Ce document décrit ce qui a été ajouté sur la branche `integration` après le
lot 1 : les comptes et les transactions passent par SQLite, et la fenêtre
principale réunit les cinq écrans.

## Organisation des fichiers

Un dossier par fonctionnalité dans `qt_widget/`. Chaque dossier déclare ses
fichiers dans un `.pri` que `qt_widget.pro` inclut : Qt Creator affiche ainsi
un nœud par dossier. Un fichier porte le nom de sa classe.

| Dossier | Contenu |
|---|---|
| `donnees/` | `BaseDeDonnees` (ouverture, tables, réinitialisation), `FiltreTransaction`, `IAgregateurTransactions` |
| `comptes/` | `Compte`, `TypeCompte`, `GestionCompte`, `ComptesWidget`, `DialogAjouterCompte` |
| `transactions/` | `Transaction`, `TypeTransaction`, `GestionnaireTransaction`, `TransactionsWidget`, `DialogTransaction` |
| `categories/` | `Categorie`, `GestionnaireCategories`, `CategoriesWidget` |
| `budgets/` | `Budget`, `GestionnaireBudgets`, `BudgetsWidget` |
| `tableau_bord/` | `TableauBordWidget` |
| `interface/` | `Theme` (couleurs, feuille de style, icônes), `Format` (montants et dates) |
| `ressources/` | Icônes et police |

À la racine restent `main.cpp`, `MainWindow` et le `.pro`. Dans chaque
dossier on retrouve la même suite : l'entité, son gestionnaire (accès à la
base), puis son écran.

## Données

- **Comptes (lot 3).** `GestionCompte` lit et écrit la table `compte`. Les
  identifiants viennent de l'AUTOINCREMENT. Le solde actuel n'est pas stocké :
  il vaut le solde initial plus les revenus moins les dépenses du compte
  (décision 1). Un compte qui porte des transactions ne peut pas être supprimé
  (décision 5).
- **Transactions (lot 2).** `GestionnaireTransaction` lit et écrit la table
  `transaction_` et sert d'agrégateur aux catégories et aux budgets
  (`IAgregateurTransactions`). Le filtre passe par `FiltreTransaction`.
- **Réinitialisation.** Le bouton du bas de la barre latérale demande une
  confirmation, puis appelle `BaseDeDonnees::reinitialiser()` : la base revient
  aux catégories par défaut.

## Écrans

| Écran | Fichier | Contenu |
|---|---|---|
| Tableau de bord | `TableauBordWidget` | Patrimoine total, revenus et dépenses du mois, budgets en dépassement, six derniers mois, dépenses par catégorie, dernières transactions, budgets du mois. Navigation de mois en mois. |
| Comptes | `ComptesWidget`, `DialogAjouterCompte` | Liste avec solde initial, solde actuel et nombre de transactions. Ajout, modification, ordre, suppression. |
| Transactions | `TransactionsWidget`, `DialogTransaction` | Recherche dans les descriptions, type, période, compte, catégorie, montant minimum et maximum. Totaux de la sélection en bas de page. |
| Budgets | `BudgetsWidget` | Plafond, consommé et progression pour le mois choisi. La barre passe à l'orange à 80 %, au rouge au-delà du plafond. |
| Catégories | `CategoriesWidget` | Nom, type, couleur, nombre de transactions et total sur une période. |

Les écrans se préviennent par signaux : une modification des comptes ou des
transactions rafraîchit toutes les pages, et `categoriesChanged` met à jour
les listes des budgets, des transactions et le tableau de bord.

Raccourcis : Ctrl+1 à Ctrl+5 pour les pages, Ctrl+N pour un nouveau compte ou
une nouvelle transaction, Suppr pour supprimer la ligne choisie dans ces
deux listes.

## Apparence

- `Theme` porte les couleurs (thème clair et thème sombre), la feuille de
  style et les icônes. Le choix du thème est gardé dans `QSettings`.
- Les widgets ne fixent pas de couleur eux-mêmes : ils prennent un rôle
  (propriété `role` : titre, etiquette, chiffre, carte, primaire, danger...)
  et la feuille de style fait le reste.
- `Format` écrit les montants (`12 000 F CFA`), les dates et les mois en
  français.
- Ressources : icônes SVG dans `ressources/icones`, police Outfit dans
  `ressources/polices` (licence SIL Open Font License, texte dans
  `ressources/polices/OFL.txt`). Le module `svg` est ajouté au `.pro` pour les
  icônes et `charts` pour les graphiques.

## Vérifié

- Compilation sans erreur ni avertissement avec Qt 5.12.12, kits MinGW 7.3
  32 bits et 64 bits.
- Rendu des cinq pages et des deux fenêtres de saisie, en thème clair et en
  thème sombre, sur une base de démonstration (4 comptes, 79 transactions de
  juillet à décembre, 3 budgets) : soldes actuels, totaux du mois, dépassement
  de budget et graphiques affichent les bonnes valeurs.

## Pas encore vérifié

- Les parcours à la souris de bout en bout : saisir une transaction depuis la
  fenêtre, modifier un compte, changer de filtre, réinitialiser. Le code est
  compilé et les écrans s'affichent, mais ces gestes n'ont pas été rejoués un
  par un.
- L'affichage sur un écran à mise à l'échelle (125 % ou 150 %) : Qt 5.12
  n'active pas cette mise à l'échelle par défaut.

## Reste à faire

1. Rejouer les parcours ci-dessus et corriger ce qui en sort.
2. Rapport : diagrammes UML et manuel utilisateur.
3. Fusionner `integration` dans `main` une fois le groupe d'accord.
