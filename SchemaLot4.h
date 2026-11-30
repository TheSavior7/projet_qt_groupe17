#pragma once
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>

// Tables du Lot 4. En production, le schéma appartient au Lot 1 :
// cette fonction sert aux tests autonomes du Lot 4 et de référence pour le Lot 1.
// Pense à activer les clés étrangères à l'ouverture de la base :
//     PRAGMA foreign_keys = ON;
inline bool creerTablesLot4(QSqlDatabase db, QString *erreur = nullptr)
{
    const QStringList requetes = {
        "CREATE TABLE IF NOT EXISTS categorie ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  nom TEXT NOT NULL UNIQUE,"
        "  type TEXT NOT NULL CHECK(type IN ('revenu','depense')),"
        "  couleur TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS budget ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  nom TEXT NOT NULL,"
        "  plafond REAL NOT NULL CHECK(plafond > 0),"
        "  date_debut TEXT NOT NULL,"
        "  date_fin TEXT NOT NULL)",

        // Pas de ON DELETE CASCADE côté catégorie : la règle de K3
        // (suppression d'une catégorie) est une décision de groupe.
        "CREATE TABLE IF NOT EXISTS budget_categorie ("
        "  budget_id INTEGER NOT NULL REFERENCES budget(id) ON DELETE CASCADE,"
        "  categorie_id INTEGER NOT NULL REFERENCES categorie(id),"
        "  PRIMARY KEY (budget_id, categorie_id))"
    };
    for (const QString &sql : requetes) {
        QSqlQuery q(db);
        if (!q.exec(sql)) {
            if (erreur) *erreur = q.lastError().text();
            return false;
        }
    }
    return true;
}
