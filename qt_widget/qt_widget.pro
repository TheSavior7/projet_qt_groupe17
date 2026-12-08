QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    BaseDeDonnees.cpp \
    Budget.cpp \
    BudgetsWidget.cpp \
    Categorie.cpp \
    CategoriesWidget.cpp \
    FiltreTransaction.cpp \
    GestionnaireBudgets.cpp \
    GestionnaireCategories.cpp \
    GestionnaireTransaction.cpp \
    Transaction.cpp \
    compte.cpp \
    dialogajoutercompte.cpp \
    gestioncompte.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    BaseDeDonnees.h \
    Budget.h \
    BudgetsWidget.h \
    Categorie.h \
    CategoriesWidget.h \
    FiltreTransaction.h \
    GestionnaireBudgets.h \
    GestionnaireCategories.h \
    GestionnaireTransaction.h \
    IAgregateurTransactions.h \
    Transaction.h \
    TypeTransaction.h \
    compte.h \
    dialogajoutercompte.h \
    gestioncompte.h \
    mainwindow.h \
    typecompte.h

FORMS += \
    dialogAjouterCompte.ui \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
