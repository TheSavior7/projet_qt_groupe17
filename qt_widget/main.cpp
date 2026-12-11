#include "MainWindow.h"
#include "BaseDeDonnees.h"
#include "Theme.h"
#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("Cashflood");
    QIcon icone;
    icone.addFile(":/icone/cashflood-64.png");
    icone.addFile(":/icone/cashflood-256.png");
    a.setWindowIcon(icone);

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

    // --ouverture=1.2 fige l'écran d'ouverture à cet instant, pour le vérifier sur une capture
    double instant = -1;
    for (const QString &argument : a.arguments()) {
        if (argument.startsWith("--ouverture="))
            instant = argument.mid(12).toDouble();
    }

    MainWindow w(nullptr, instant);
    w.show();
    int resultat = a.exec();

    base.fermer();
    return resultat;
}
