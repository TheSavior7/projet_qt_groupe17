# Lot 1 : modèle de données et base SQLite

Cas d'usage couverts : S1 (lancer l'application, ouvrir ou créer la base) et
S2 (réinitialiser les données). Le reste du lot, c'est le socle que les trois
autres lots utilisent.

## Les fichiers

| Fichier | Rôle |
|---|---|
| transactions/TypeTransaction.h | enum Revenu / Depense (repris du lot 2, inchangé) |
| comptes/TypeCompte.h | enum MobileMoney, Especes, Epargne, Banque, Autre (repris du lot 3, inchangé) |
| comptes/Compte.h / .cpp | entité Compte (reprise du lot 3, inchangée) |
| transactions/Transaction.h / .cpp | entité Transaction (reprise du lot 2, complétée) |
| categories/Categorie.h / .cpp | entité Categorie (réécrite) |
| budgets/Budget.h / .cpp | entité Budget (réécrite) |
| donnees/FiltreTransaction.h / .cpp | critères de recherche, réécrit |
| donnees/BaseDeDonnees.h / .cpp | ouverture, schéma, catégories par défaut, réinitialisation |
| main.cpp | ouvre la base avant d'afficher la fenêtre |
| .gitignore | fichiers de compilation, .pro.user, base locale |

## Ce qui change par rapport à ce qui existait

**Transaction**
- `libelle` devient `description`, comme dans le sujet et le schéma :
  `getDescription()` et `changerDescription()`.
- La description est facultative : `changerDescription("")` est accepté
  (le schéma autorise une description vide).
- Ajout de `estValide()`, `montantSigne()` (+ pour un revenu, - pour une
  dépense), `setId()` (pour l'id donné par la base) et `changerType()`.
- `modifierDate()` n'interdit plus les dates futures : on n'avait rien décidé
  là-dessus, et une dépense prévue doit pouvoir se saisir.
- Le constructeur complet ne prend plus d'id : c'est la base qui le donne.

**Categorie** : classe à attributs privés au lieu d'une struct. `type` est un
`TypeTransaction` et non plus une chaîne. Couleur par défaut `#A9602F`.
`estValide()` vérifie le nom et le format `#RRGGBB`.

**Budget** : classe à attributs privés. Plus de `dateDebut` ni `dateFin`
(décision 4 : budget mensuel, le mois est passé au calcul). `estValide()`
demande un nom, un plafond positif et au moins une catégorie.

**FiltreTransaction** : reste une struct à champs publics, c'est voulu (un
paquet de paramètres qu'on remplit à la carte). Les valeurs par défaut veulent
dire "pas de filtre" : `-1` pour les id, le type et les montants, une date
invalide, une liste ou un texte vides.

## Utiliser la base

L'application ouvre la base au démarrage (`main.cpp`), dans le dossier de
données de l'utilisateur (`%APPDATA%/Cashflood/cashflood.db` sous Windows).
C'est la connexion par défaut de Qt : dans un gestionnaire, un `QSqlQuery`
créé sans argument l'utilise.

```cpp
QSqlQuery requete;
requete.prepare("INSERT INTO compte (nom, type, solde_initial, position) "
                "VALUES (:nom, :type, :solde, :position)");
requete.bindValue(":nom", compte.getNom());
requete.bindValue(":type", static_cast<int>(compte.getType()));
...
requete.exec();
compte.setId(requete.lastInsertId().toInt());
```

Les enums sont stockés en entier (`static_cast<int>`), les dates en texte
`AAAA-MM-JJ` (`date.toString(Qt::ISODate)`).

## Filtrer et additionner

Une seule façon d'écrire une requête filtrée, pour la liste comme pour un
total :

```cpp
FiltreTransaction filtre;
filtre.categorieIds = budget.getCategorieIds();
filtre.type = static_cast<int>(TypeTransaction::Depense);
filtre.dateDebut = QDate(annee, mois, 1);
filtre.dateFin = filtre.dateDebut.addMonths(1).addDays(-1);

QSqlQuery requete;
requete.prepare("SELECT COALESCE(SUM(montant), 0) FROM transaction_" + filtre.clauseWhere());
filtre.lierValeurs(requete);
requete.exec();
```

`clauseWhere()` n'écrit que des paramètres nommés (`:compteId`, `:texte`...),
`lierValeurs()` leur donne leur valeur. Aucune valeur saisie par l'utilisateur
n'est collée dans le texte de la requête, donc pas d'injection SQL possible.

## Règles que la base applique d'elle-même

- `PRAGMA foreign_keys = ON` à chaque ouverture : sans lui, SQLite ignore les
  clés étrangères.
- Supprimer un compte qui a des transactions échoue (décision 5).
- Supprimer une catégorie utilisée par une transaction ou un budget échoue
  (décision 6).
- Supprimer un budget supprime ses liens dans `budget_categorie`.
- Un montant ou un plafond nul ou négatif est refusé.

Les gestionnaires doivent quand même vérifier avant, pour afficher un message
clair au lieu de l'erreur SQL.

## Réinitialisation (S2)

`BaseDeDonnees::instance().reinitialiser()` vide les tables dans l'ordre
`budget_categorie`, `transaction_`, `budget`, `categorie`, `compte`, remet les
compteurs d'id à zéro, puis recrée les 14 catégories par défaut (10 dépenses,
4 revenus). Tout se fait dans une transaction : en cas d'erreur, rien n'est
effacé.

## Vérifié

Un programme de test, compilé à part avec les seuls fichiers du lot 1, passe
ses 27 vérifications : création de la base, clés étrangères actives, 14
catégories, sommes filtrées (période, type, plusieurs catégories, intervalle
de montant, texte), tentative d'injection sans effet, suppressions refusées ou
en cascade, réinitialisation avec ids repartis de 1, et les `estValide()`.

## Ce qui ne compile pas encore sur cette branche

Le code des lots 2 et 4 utilise encore l'ancien modèle (`getLibelle()`,
`Categorie` et `Budget` en struct, budget avec dates, type en chaîne). Il est
adapté sur la branche `integration` ; le détail est dans
`docs/adaptations-lot1.md`.
