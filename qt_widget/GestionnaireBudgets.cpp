#include "GestionnaireBudgets.h"
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Budget depuisRequete(const QSqlQuery &q)
{
    Budget b;
    b.id        = q.value(0).toInt();
    b.nom       = q.value(1).toString();
    b.plafond   = q.value(2).toDouble();
    b.dateDebut = QDate::fromString(q.value(3).toString(), Qt::ISODate);
    b.dateFin   = QDate::fromString(q.value(4).toString(), Qt::ISODate);
    return b;
}
} // namespace

GestionnaireBudgets::GestionnaireBudgets(const IAgregateurTransactions *agregateur)
    : m_agregateur(agregateur)
{
}

bool GestionnaireBudgets::valider(const Budget &b) const
{
    if (b.nom.trimmed().isEmpty()) {
        m_erreur = "Le nom du budget est obligatoire.";
        return false;
    }
    if (b.plafond <= 0.0) {
        m_erreur = "Le plafond doit être strictement positif.";
        return false;
    }
    if (!b.dateDebut.isValid() || !b.dateFin.isValid() || b.dateDebut > b.dateFin) {
        m_erreur = "La période est invalide (la date de début doit précéder la date de fin).";
        return false;
    }
    if (b.categorieIds.isEmpty()) {
        m_erreur = "Choisis au moins une catégorie.";
        return false;
    }
    return true;
}

bool GestionnaireBudgets::enregistrerLiens(int budgetId, const QList<int> &categorieIds)
{
    QSqlQuery del;
    del.prepare("DELETE FROM budget_categorie WHERE budget_id = ?");
    del.addBindValue(budgetId);
    if (!del.exec()) {
        m_erreur = del.lastError().text();
        return false;
    }
    QSet<int> uniques;
    for (int id : categorieIds)
        uniques.insert(id);
    for (int categorieId : uniques) {
        QSqlQuery ins;
        ins.prepare("INSERT INTO budget_categorie (budget_id, categorie_id) VALUES (?, ?)");
        ins.addBindValue(budgetId);
        ins.addBindValue(categorieId);
        if (!ins.exec()) {
            m_erreur = ins.lastError().text();
            return false;
        }
    }
    return true;
}

QList<int> GestionnaireBudgets::chargerLiens(int budgetId) const
{
    QList<int> ids;
    QSqlQuery q;
    q.prepare("SELECT categorie_id FROM budget_categorie WHERE budget_id = ? ORDER BY categorie_id");
    q.addBindValue(budgetId);
    if (q.exec())
        while (q.next())
            ids.append(q.value(0).toInt());
    return ids;
}

bool GestionnaireBudgets::creer(Budget &b)
{
    if (!valider(b))
        return false;

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        m_erreur = db.lastError().text();
        return false;
    }

    QSqlQuery q;
    q.prepare("INSERT INTO budget (nom, plafond, date_debut, date_fin) VALUES (?, ?, ?, ?)");
    q.addBindValue(b.nom.trimmed());
    q.addBindValue(b.plafond);
    q.addBindValue(b.dateDebut.toString(Qt::ISODate));
    q.addBindValue(b.dateFin.toString(Qt::ISODate));
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        db.rollback();
        return false;
    }
    const int nouvelId = q.lastInsertId().toInt();

    if (!enregistrerLiens(nouvelId, b.categorieIds)) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        m_erreur = db.lastError().text();
        db.rollback();
        return false;
    }
    b.id = nouvelId;
    return true;
}

bool GestionnaireBudgets::modifier(const Budget &b)
{
    if (b.id < 0) {
        m_erreur = "Budget inconnu.";
        return false;
    }
    if (!valider(b))
        return false;

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        m_erreur = db.lastError().text();
        return false;
    }

    QSqlQuery q;
    q.prepare("UPDATE budget SET nom = ?, plafond = ?, date_debut = ?, date_fin = ? WHERE id = ?");
    q.addBindValue(b.nom.trimmed());
    q.addBindValue(b.plafond);
    q.addBindValue(b.dateDebut.toString(Qt::ISODate));
    q.addBindValue(b.dateFin.toString(Qt::ISODate));
    q.addBindValue(b.id);
    if (!q.exec() || !enregistrerLiens(b.id, b.categorieIds)) {
        if (q.lastError().isValid())
            m_erreur = q.lastError().text();
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        m_erreur = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

bool GestionnaireBudgets::supprimer(int id)
{
    // budget_categorie est nettoyée par ON DELETE CASCADE
    // (nécessite PRAGMA foreign_keys = ON). On la vide aussi explicitement par sécurité.
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        m_erreur = db.lastError().text();
        return false;
    }
    QSqlQuery liens;
    liens.prepare("DELETE FROM budget_categorie WHERE budget_id = ?");
    liens.addBindValue(id);
    QSqlQuery q;
    q.prepare("DELETE FROM budget WHERE id = ?");
    q.addBindValue(id);
    if (!liens.exec() || !q.exec()) {
        m_erreur = liens.lastError().isValid() ? liens.lastError().text() : q.lastError().text();
        db.rollback();
        return false;
    }
    return db.commit();
}

QList<Budget> GestionnaireBudgets::tous() const
{
    QList<Budget> liste;
    QSqlQuery q("SELECT id, nom, plafond, date_debut, date_fin FROM budget "
                "ORDER BY date_debut DESC, nom COLLATE NOCASE");
    while (q.next())
        liste.append(depuisRequete(q));
    for (Budget &b : liste)               // après la boucle : pas de curseurs imbriqués
        b.categorieIds = chargerLiens(b.id);
    return liste;
}

std::optional<Budget> GestionnaireBudgets::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, nom, plafond, date_debut, date_fin FROM budget WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        Budget b = depuisRequete(q);
        b.categorieIds = chargerLiens(b.id);
        return b;
    }
    return std::nullopt;
}

// B4 : lecture des transactions via les catégories visées, sur la période du budget.
// Seules les dépenses comptent dans la consommation.
double GestionnaireBudgets::consommation(const Budget &b) const
{
    if (!m_agregateur)
        return 0.0;
    FiltreTransaction f;
    f.dateDebut    = b.dateDebut;
    f.dateFin      = b.dateFin;
    f.type         = "depense";
    f.categorieIds = b.categorieIds;
    return m_agregateur->somme(f);
}

double GestionnaireBudgets::pourcentage(const Budget &b) const
{
    return b.plafond > 0.0 ? consommation(b) / b.plafond * 100.0 : 0.0;
}

// B5 : même lecture que B4, avec un seuil.
bool GestionnaireBudgets::plafondDepasse(const Budget &b) const
{
    return consommation(b) > b.plafond;
}
