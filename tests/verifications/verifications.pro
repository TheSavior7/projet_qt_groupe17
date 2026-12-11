# Vérifications automatiques : programme console qui reprend les sources de l'application
QT += core gui widgets sql charts svg printsupport
CONFIG += c++17 console
CONFIG -= app_bundle
TARGET = verifications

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

SOURCES += main.cpp
RESOURCES += $$APPLI/ressources/ressources.qrc
