QT += core gui sql charts svg printsupport
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
TARGET = Cashflood

# Un dossier par fonctionnalité. Chaque dossier liste ses fichiers dans son .pri.
include(donnees/donnees.pri)
include(interface/interface.pri)
include(comptes/comptes.pri)
include(transactions/transactions.pri)
include(categories/categories.pri)
include(budgets/budgets.pri)
include(echeances/echeances.pri)
include(objectifs/objectifs.pri)
include(echanges/echanges.pri)
include(rapport/rapport.pri)
include(tableau_bord/tableau_bord.pri)
include(bourse/bourse.pri)
include(parametres/parametres.pri)

# La fenêtre principale réunit les écrans
SOURCES +=     main.cpp     MainWindow.cpp

HEADERS +=     MainWindow.h

# Icône de l'exécutable sous Windows
RC_ICONS = ressources/cashflood.ico

RESOURCES +=     ressources/ressources.qrc
