#include "BaseDeDonnees.h"
#include "TypeTransaction.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>
#include <QVariant>

BaseDeDonnees::BaseDeDonnees()
{
}

BaseDeDonnees &BaseDeDonnees::instance()
{
    static BaseDeDonnees unique;
    return unique;
}

bool BaseDeDonnees::executer(const QString &sql)
{
    QSqlQuery requete(db);
    if (!requete.exec(sql)) {
        erreur = requete.lastError().text();
        return false;
    }
    return true;
}

bool BaseDeDonnees::ouvrir(const QString &chemin)
{
    if (db.isOpen())
        return true;

    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(chemin);
    if (!db.open()) {
        erreur = db.lastError().text();
        return false;
    }

    // SQLite ignore les clés étrangères tant qu'on ne les active pas,
    // et il faut le refaire à chaque ouverture. Sans ça, ON DELETE RESTRICT ne bloque rien.
    if (!executer("PRAGMA foreign_keys = ON"))
        return false;

    if (!creerTables())
        return false;

    // Première ouverture : la base vient d'être créée, on la remplit
    QSqlQuery compte(db);
    if (compte.exec("SELECT COUNT(*) FROM categorie") && compte.next()
        && compte.value(0).toInt() == 0)
        return insererCategoriesParDefaut();

    return true;
}

bool BaseDeDonnees::creerTables()
{
    // "transaction" est un mot réservé en SQL, d'où transaction_
    QStringList tables;
    tables << "CREATE TABLE IF NOT EXISTS compte ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " nom TEXT NOT NULL,"
              " type INTEGER NOT NULL,"
              " solde_initial REAL NOT NULL DEFAULT 0,"
              " position INTEGER NOT NULL DEFAULT 0)"

           << "CREATE TABLE IF NOT EXISTS categorie ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " nom TEXT NOT NULL UNIQUE,"
              " type INTEGER NOT NULL,"
              " couleur TEXT NOT NULL DEFAULT '#A9602F')"

           << "CREATE TABLE IF NOT EXISTS transaction_ ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " compte_id INTEGER NOT NULL,"
              " categorie_id INTEGER NOT NULL,"
              " montant REAL NOT NULL CHECK(montant > 0),"
              " date TEXT NOT NULL,"
              " description TEXT,"
              " type INTEGER NOT NULL,"
              " FOREIGN KEY(compte_id) REFERENCES compte(id) ON DELETE RESTRICT,"
              " FOREIGN KEY(categorie_id) REFERENCES categorie(id) ON DELETE RESTRICT)"

           << "CREATE TABLE IF NOT EXISTS budget ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " nom TEXT NOT NULL,"
              " plafond REAL NOT NULL CHECK(plafond > 0))"

           << "CREATE TABLE IF NOT EXISTS budget_categorie ("
              " budget_id INTEGER NOT NULL,"
              " categorie_id INTEGER NOT NULL,"
              " PRIMARY KEY(budget_id, categorie_id),"
              " FOREIGN KEY(budget_id) REFERENCES budget(id) ON DELETE CASCADE,"
              " FOREIGN KEY(categorie_id) REFERENCES categorie(id) ON DELETE RESTRICT)"

           << "CREATE INDEX IF NOT EXISTS idx_tr_compte ON transaction_(compte_id)"
           << "CREATE INDEX IF NOT EXISTS idx_tr_categorie ON transaction_(categorie_id)"
           << "CREATE INDEX IF NOT EXISTS idx_tr_date ON transaction_(date)";

    for (int i = 0; i < tables.size(); i++) {
        if (!executer(tables[i]))
            return false;
    }
    return true;
}

bool BaseDeDonnees::insererCategoriesParDefaut()
{
    struct Defaut
    {
        QString nom;
        TypeTransaction type;
        QString couleur;
    };

    QList<Defaut> categories;
    categories << Defaut{"Alimentation", TypeTransaction::Depense, "#C0392B"}
               << Defaut{"Transport", TypeTransaction::Depense, "#D35400"}
               << Defaut{"Logement", TypeTransaction::Depense, "#8E44AD"}
               << Defaut{"Eau et électricité", TypeTransaction::Depense, "#2980B9"}
               << Defaut{"Communication", TypeTransaction::Depense, "#16A085"}
               << Defaut{"Santé", TypeTransaction::Depense, "#E74C3C"}
               << Defaut{"Éducation", TypeTransaction::Depense, "#2C3E50"}
               << Defaut{"Habillement", TypeTransaction::Depense, "#A9602F"}
               << Defaut{"Loisirs", TypeTransaction::Depense, "#F39C12"}
               << Defaut{"Autres dépenses", TypeTransaction::Depense, "#7F8C8D"}
               << Defaut{"Salaire", TypeTransaction::Revenu, "#27AE60"}
               << Defaut{"Commerce", TypeTransaction::Revenu, "#2ECC71"}
               << Defaut{"Dons reçus", TypeTransaction::Revenu, "#1ABC9C"}
               << Defaut{"Autres revenus", TypeTransaction::Revenu, "#95A5A6"};

    // Tout ou rien : une erreur au milieu ne laisse pas une liste à moitié remplie
    db.transaction();
    QSqlQuery requete(db);
    requete.prepare("INSERT INTO categorie (nom, type, couleur) VALUES (:nom, :type, :couleur)");
    for (int i = 0; i < categories.size(); i++) {
        requete.bindValue(":nom", categories[i].nom);
        requete.bindValue(":type", static_cast<int>(categories[i].type));
        requete.bindValue(":couleur", categories[i].couleur);
        if (!requete.exec()) {
            erreur = requete.lastError().text();
            db.rollback();
            return false;
        }
    }
    return db.commit();
}

bool BaseDeDonnees::reinitialiser()
{
    // Ordre inverse des dépendances : une table est vidée avant celles qu'elle référence,
    // sinon les clés étrangères refusent la suppression
    QStringList ordre;
    ordre << "budget_categorie" << "transaction_" << "budget" << "categorie" << "compte";

    db.transaction();
    for (int i = 0; i < ordre.size(); i++) {
        if (!executer("DELETE FROM " + ordre[i])) {
            db.rollback();
            return false;
        }
    }
    // Les identifiants repartent de 1
    if (!executer("DELETE FROM sqlite_sequence")) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        erreur = db.lastError().text();
        return false;
    }

    return insererCategoriesParDefaut();
}

QSqlDatabase &BaseDeDonnees::connexion()
{
    return db;
}

void BaseDeDonnees::fermer()
{
    if (db.isOpen())
        db.close();
}

QString BaseDeDonnees::derniereErreur() const
{
    return erreur;
}
