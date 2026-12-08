#include "mainwindow.h"
#include "BaseDeDonnees.h"
#include "Theme.h"
#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("Cashflood");

    // La base vit dans le dossier de données de l'utilisateur, pas à côté de l'exécutable
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dossier);

    BaseDeDonnees &base = BaseDeDonnees::instance();
    if (!base.ouvrir(dossier + "/cashflood.db")) {
        QMessageBox::critical(nullptr, "Ca$hfl00d",
                              "Impossible d'ouvrir la base de données :\n" + base.derniereErreur());
        return 1;
    }

    // Polices, couleurs et feuille de style, avant de créer le premier écran
    Theme::charger(a);

    MainWindow w;
    w.show();
    int resultat = a.exec();

    base.fermer();
    return resultat;
}
