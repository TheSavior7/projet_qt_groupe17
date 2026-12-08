#ifndef BASEDEDONNEES_H
#define BASEDEDONNEES_H
#include <QString>
#include <QSqlDatabase>

// Une seule base pour toute l'application, d'où le singleton.
// La connexion ouverte est la connexion par défaut de Qt : un QSqlQuery
// créé sans préciser de base l'utilise directement.
class BaseDeDonnees
{
private:
    QSqlDatabase db;
    QString erreur;

    BaseDeDonnees();
    BaseDeDonnees(const BaseDeDonnees &) = delete;
    BaseDeDonnees &operator=(const BaseDeDonnees &) = delete;

    bool executer(const QString &sql);

public:
    static BaseDeDonnees &instance();

    bool ouvrir(const QString &chemin);
    bool creerTables();
    bool insererCategoriesParDefaut();
    bool reinitialiser();
    QSqlDatabase &connexion();
    void fermer();

    QString derniereErreur() const;
};

#endif // BASEDEDONNEES_H
