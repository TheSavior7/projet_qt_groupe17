# Ca$hfl00d

Application de bureau de gestion de budget personnel, projet du groupe 17.
C++17, Qt 5.12 (Widgets, SQL, Charts) et SQLite.

## Fonctionnalités

- Comptes (Mobile Money, espèces, épargne, banque), soldes et patrimoine,
  archivage, virements entre comptes.
- Transactions : saisie, recherche, filtres, export et import CSV.
- Catégories et budgets mensuels avec alerte de dépassement.
- Échéances récurrentes et repérage des dépenses régulières.
- Objectifs d'épargne et simulateur (intérêts composés, inflation).
- Tableau de bord du mois et rapport mensuel en PDF.
- Thème clair et thème sombre.

## Compiler et lancer

1. Installer Qt 5.12.12 avec un kit MinGW 7.3 (32 ou 64 bits) et Qt Charts.
2. Ouvrir `qt_widget/qt_widget.pro` dans Qt Creator, choisir le kit.
3. Compiler et lancer (Ctrl+R).

La base `cashflood.db` est créée au premier lancement dans le dossier de
données de l'utilisateur (`%APPDATA%\Cashflood` sous Windows).

## Vérifier

- Vérifications automatiques : ouvrir `tests/verifications/verifications.pro`,
  compiler et lancer. Le programme affiche chaque contrôle et renvoie le
  nombre d'échecs.
- Tests à la souris : `docs/tests-manuels.md`.

## Documentation

| Fichier | Contenu |
|---|---|
| `docs/rapport/Rapport-Cashflood-groupe17.pdf` | Rapport du projet : UML, conception, manuel, tests |
| `docs/interface-et-donnees.md` | Organisation du code, données, écrans |
| `docs/lot1-modele-persistance.md` | Modèle et base de données (lot 1) |
| `docs/etat-des-lieux.md` | Intégration des lots |
| `docs/adaptations-lot1.md` | Alignement des lots sur le modèle commun |
| `docs/tests-manuels.md` | Tests de l'interface pas à pas |

## Branches

`integration` réunit le travail de tous les lots et sert de base. Partir de
cette branche pour toute nouvelle modification.
