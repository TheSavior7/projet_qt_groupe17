#ifndef BASEDEDONNEES_H
#define BASEDEDONNEES_H
#include <QString>
#include <QSqlDatabase>

// Noms des deux catégories réservées aux virements entre comptes
namespace Virement
{
    constexpr const char *recu = "Virement reçu";
    constexpr const char *emis = "Virement émis";
}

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
    bool colonneExiste(const QString &table, const QString &colonne);
    bool migrer();                       // ajoute aux anciennes bases ce qui leur manque
    bool insererCategoriesInternes();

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
