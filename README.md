# Ca$hfl00d

Application de bureau de gestion de budget personnel, projet du groupe 17 (IFRI).
C++17, Qt 5.12 (Widgets, SQL, Charts, Test) et SQLite.

## Fonctionnalités

- Comptes (Mobile Money, espèces, épargne, banque), soldes et patrimoine,
  archivage, virements entre comptes.
- Transactions : saisie, recherche, filtres, export et import CSV,
  annuler et rétablir (Ctrl+Z, Ctrl+Y).
- Catégories et budgets mensuels, alerte avant de dépasser un plafond.
- Échéances récurrentes, calendrier, repérage des dépenses régulières.
- Objectifs d'épargne et simulateur (intérêts composés, inflation).
- Bourse : huit titres avec leurs cours de 2019 à 2026 fournis avec
  l'application, positions, plus-value en F CFA, graphique en chandeliers.
- Tableau de bord du mois, solde prévu, rapport mensuel en PDF.
- Paramètres : sept thèmes, animations, sauvegarde et restauration,
  données d'exemple, réinitialisation.

Le rapport (section 1.4) classe tout ce qui était demandé, ce qui est fait
et ce qui a été ajouté.

## Lancer

Sans rien installer (Windows 64 bits) : double-cliquer sur
`executable/Cashflood/Cashflood.exe`. Voir `executable/LISEZMOI.txt`.

Depuis les sources :

1. Installer Qt 5.12.12 avec un kit MinGW 7.3 (32 ou 64 bits) et Qt Charts.
2. Ouvrir `qt_widget/qt_widget.pro` dans Qt Creator, choisir le kit.
3. Compiler et lancer (Ctrl+R).

La base `cashflood.db` et le fichier `reglages.ini` sont créés au premier
lancement dans le dossier de données de l'utilisateur (`%APPDATA%\Cashflood`
sous Windows). Les deux façons de lancer partagent cette base.

## Vérifier

Ouvrir `tests/tests.pro` dans Qt Creator, qui contient deux projets :

- `unitaires` : tests Qt Test (24 fonctions), sur une base temporaire.
- `verifications` : 42 contrôles des règles métier sur une base remplie.
  Le programme affiche chaque contrôle et renvoie le nombre d'échecs.

Tests à la souris : `docs/tests-manuels.md`.

## Documentation

| Fichier | Contenu |
|---|---|
| `docs/rapport/Rapport-Cashflood-groupe17.pdf` | Rapport du projet : bilan, UML, conception, manuel, tests |
| `docs/interface-et-donnees.md` | Organisation du code, données, écrans |
| `docs/lot1-modele-persistance.md` | Modèle et base de données (lot 1) |
| `docs/etat-des-lieux.md` | Intégration des lots |
| `docs/adaptations-lot1.md` | Alignement des lots sur le modèle commun |
| `docs/tests-manuels.md` | Tests de l'interface pas à pas |

## Branches

`main` est la branche rendue. `integration` a servi à réunir les lots ; elle
est à jour avec `main`.
