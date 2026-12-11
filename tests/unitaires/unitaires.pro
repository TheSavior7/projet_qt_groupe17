# Tests unitaires Qt Test : reprennent les sources de l'application sans sa fenêtre principale
QT += core gui widgets sql charts svg printsupport testlib
CONFIG += c++17 console testcase
CONFIG -= app_bundle
TARGET = tst_cashflood

APPLI = $$PWD/../../qt_widget
INCLUDEPATH += $$APPLI

include($$APPLI/donnees/donnees.pri)
include($$APPLI/interface/interface.pri)
include($$APPLI/comptes/comptes.pri)
include($$APPLI/transactions/transactions.pri)
include($$APPLI/categories/categories.pri)
include($$APPLI/budgets/budgets.pri)
include($$APPLI/echeances/echeances.pri)
include($$APPLI/objectifs/objectifs.pri)
include($$APPLI/echanges/echanges.pri)
include($$APPLI/rapport/rapport.pri)
include($$APPLI/bourse/bourse.pri)
include($$APPLI/parametres/parametres.pri)

SOURCES += tst_cashflood.cpp
RESOURCES += $$APPLI/ressources/ressources.qrc
