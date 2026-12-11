#include "BaseDeDonnees.h"
#include "TypeTransaction.h"
#include <QFile>
#include <QFileInfo>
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
    if (!migrer())
        return false;

    // Première ouverture : la base vient d'être créée, on la remplit
    QSqlQuery compte(db);
    if (compte.exec("SELECT COUNT(*) FROM categorie WHERE interne = 0") && compte.next()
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
              " position INTEGER NOT NULL DEFAULT 0,"
              " archive INTEGER NOT NULL DEFAULT 0)"

           << "CREATE TABLE IF NOT EXISTS categorie ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " nom TEXT NOT NULL UNIQUE,"
              " type INTEGER NOT NULL,"
              " couleur TEXT NOT NULL DEFAULT '#A9602F',"
              " interne INTEGER NOT NULL DEFAULT 0)"

           << "CREATE TABLE IF NOT EXISTS transaction_ ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " compte_id INTEGER NOT NULL,"
              " categorie_id INTEGER NOT NULL,"
              " montant REAL NOT NULL CHECK(montant > 0),"
              " date TEXT NOT NULL,"
              " description TEXT,"
              " type INTEGER NOT NULL,"
              " lien_id INTEGER,"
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

           // Une échéance crée une transaction à chaque date prévue
           << "CREATE TABLE IF NOT EXISTS echeance ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " compte_id INTEGER NOT NULL,"
              " categorie_id INTEGER NOT NULL,"
              " montant REAL NOT NULL CHECK(montant > 0),"
              " description TEXT,"
              " type INTEGER NOT NULL,"
              " frequence INTEGER NOT NULL,"
              " prochaine_date TEXT NOT NULL,"
              " active INTEGER NOT NULL DEFAULT 1,"
              " FOREIGN KEY(compte_id) REFERENCES compte(id) ON DELETE RESTRICT,"
              " FOREIGN KEY(categorie_id) REFERENCES categorie(id) ON DELETE RESTRICT)"

           << "CREATE TABLE IF NOT EXISTS objectif ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " nom TEXT NOT NULL,"
              " cible REAL NOT NULL CHECK(cible > 0),"
              " echeance TEXT NOT NULL,"
              " compte_id INTEGER NOT NULL,"
              " FOREIGN KEY(compte_id) REFERENCES compte(id) ON DELETE RESTRICT)"

           // Bourse : un titre, ses cours journaliers et les positions détenues.
           // Les prix sont dans la devise du titre ; la conversion en F CFA se fait à l'affichage.
           << "CREATE TABLE IF NOT EXISTS titre ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " symbole TEXT NOT NULL UNIQUE,"
              " nom TEXT NOT NULL,"
              " place TEXT NOT NULL,"
              " devise TEXT NOT NULL)"

           << "CREATE TABLE IF NOT EXISTS cours ("
              " titre_id INTEGER NOT NULL,"
              " date TEXT NOT NULL,"
              " ouverture REAL NOT NULL,"
              " haut REAL NOT NULL,"
              " bas REAL NOT NULL,"
              " cloture REAL NOT NULL,"
              " volume REAL NOT NULL DEFAULT 0,"
              " PRIMARY KEY(titre_id, date),"
              " FOREIGN KEY(titre_id) REFERENCES titre(id) ON DELETE CASCADE)"

           << "CREATE TABLE IF NOT EXISTS position ("
              " id INTEGER PRIMARY KEY AUTOINCREMENT,"
              " titre_id INTEGER NOT NULL,"
              " quantite REAL NOT NULL CHECK(quantite > 0),"
              " prix_achat REAL NOT NULL CHECK(prix_achat > 0),"
              " frais REAL NOT NULL DEFAULT 0,"
              " date_achat TEXT NOT NULL,"
              " FOREIGN KEY(titre_id) REFERENCES titre(id) ON DELETE RESTRICT)"

           << "CREATE INDEX IF NOT EXISTS idx_tr_compte ON transaction_(compte_id)"
           << "CREATE INDEX IF NOT EXISTS idx_tr_categorie ON transaction_(categorie_id)"
           << "CREATE INDEX IF NOT EXISTS idx_tr_date ON transaction_(date)";

    for (int i = 0; i < tables.size(); i++) {
        if (!executer(tables[i]))
            return false;
    }
    return true;
}

bool BaseDeDonnees::colonneExiste(const QString &table, const QString &colonne)
{
    QSqlQuery requete(db);
    if (!requete.exec("PRAGMA table_info(" + table + ")"))
        return false;
    while (requete.next()) {
        if (requete.value(1).toString() == colonne)
            return true;
    }
    return false;
}

bool BaseDeDonnees::migrer()
{
    // Une base créée avant l'archivage et les virements n'a pas ces colonnes :
    // on les ajoute sans toucher aux données
    struct Ajout { QString table; QString colonne; QString definition; };
    const QList<Ajout> ajouts = {
        { "compte", "archive", "INTEGER NOT NULL DEFAULT 0" },
        { "categorie", "interne", "INTEGER NOT NULL DEFAULT 0" },
        { "transaction_", "lien_id", "INTEGER" },
    };
    for (const Ajout &a : ajouts) {
        if (!colonneExiste(a.table, a.colonne)
            && !executer("ALTER TABLE " + a.table + " ADD COLUMN " + a.colonne + " " + a.definition))
            return false;
    }
    return insererCategoriesInternes();
}

// Les deux catégories des virements entre comptes : réservées, jamais comptées dans les statistiques
bool BaseDeDonnees::insererCategoriesInternes()
{
    struct Interne { QString nom; TypeTransaction type; };
    const QList<Interne> internes = {
        { QString(Virement::recu), TypeTransaction::Revenu },
        { QString(Virement::emis), TypeTransaction::Depense },
    };
    for (const Interne &i : internes) {
        QSqlQuery requete(db);
        requete.prepare("SELECT id FROM categorie WHERE nom = ?");
        requete.addBindValue(i.nom);
        if (!requete.exec()) {
            erreur = requete.lastError().text();
            return false;
        }
        QSqlQuery ecriture(db);
        if (requete.next()) {
            ecriture.prepare("UPDATE categorie SET interne = 1, type = ? WHERE id = ?");
            ecriture.addBindValue(static_cast<int>(i.type));
            ecriture.addBindValue(requete.value(0).toInt());
        } else {
            ecriture.prepare("INSERT INTO categorie (nom, type, couleur, interne) VALUES (?, ?, '#6B7280', 1)");
            ecriture.addBindValue(i.nom);
            ecriture.addBindValue(static_cast<int>(i.type));
        }
        if (!ecriture.exec()) {
            erreur = ecriture.lastError().text();
            return false;
        }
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
    // Les titres et leurs cours restent : ce sont des données de marché, pas celles de l'utilisateur
    ordre << "budget_categorie" << "echeance" << "objectif" << "position" << "transaction_" << "budget"
          << "categorie" << "compte";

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

    return insererCategoriesParDefaut() && insererCategoriesInternes();
}

bool BaseDeDonnees::estVide()
{
    QSqlQuery requete(db);
    if (!requete.exec("SELECT (SELECT COUNT(*) FROM compte) + (SELECT COUNT(*) FROM transaction_)"
                      " + (SELECT COUNT(*) FROM position)") || !requete.next())
        return false;
    return requete.value(0).toInt() == 0;
}

QString BaseDeDonnees::chemin() const
{
    return db.databaseName();
}

bool BaseDeDonnees::sauvegarder(const QString &destination)
{
    QFile::remove(destination);
    // VACUUM INTO écrit une copie cohérente même pendant que la base est ouverte
    QSqlQuery requete(db);
    if (requete.exec("VACUUM INTO '" + QString(destination).replace("'", "''") + "'"))
        return true;

    // SQLite trop ancien pour VACUUM INTO : copie du fichier
    if (QFile::copy(db.databaseName(), destination))
        return true;
    erreur = "La copie vers " + destination + " a échoué.";
    return false;
}

bool BaseDeDonnees::estUneBaseCashflood(const QString &chemin, QString *raison)
{
    if (!QFileInfo::exists(chemin)) {
        if (raison) *raison = "Le fichier n'existe pas.";
        return false;
    }
    bool valide = false;
    {
        QSqlDatabase essai = QSqlDatabase::addDatabase("QSQLITE", "verification");
        essai.setDatabaseName(chemin);
        essai.setConnectOptions("QSQLITE_OPEN_READONLY");
        if (essai.open()) {
            QSqlQuery requete(essai);
            if (requete.exec("SELECT COUNT(*) FROM sqlite_master WHERE type = 'table'"
                             " AND name IN ('compte', 'categorie', 'transaction_')")
                && requete.next())
                valide = requete.value(0).toInt() == 3;
            essai.close();
        }
    }
    QSqlDatabase::removeDatabase("verification");
    if (!valide && raison)
        *raison = "Ce fichier n'est pas une sauvegarde de Ca$hfl00d.";
    return valide;
}

bool BaseDeDonnees::restaurer(const QString &source, const QString &copieSecurite)
{
    QString raison;
    if (!estUneBaseCashflood(source, &raison)) {
        erreur = raison;
        return false;
    }
    if (!sauvegarder(copieSecurite))
        return false;

    const QString actuel = db.databaseName();
    fermer();
    db = QSqlDatabase();   // plus aucune copie de la connexion, sinon Qt refuse de la retirer
    QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);

    QFile::remove(actuel);
    const bool copie = QFile::copy(source, actuel);
    if (!copie)
        QFile::copy(copieSecurite, actuel);   // on remet l'ancienne base plutôt que rien
    QFile(actuel).setPermissions(QFile::ReadOwner | QFile::WriteOwner);

    if (!ouvrir(actuel))
        return false;
    if (!copie) {
        erreur = "La sauvegarde n'a pas pu être copiée ; la base précédente a été remise.";
        return false;
    }
    return true;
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
