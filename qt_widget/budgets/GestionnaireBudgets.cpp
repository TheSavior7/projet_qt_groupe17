#include "GestionnaireBudgets.h"
#include "TypeTransaction.h"
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Budget depuisRequete(const QSqlQuery &q)
{
    Budget b;
    b.setId(q.value(0).toInt());
    b.setNom(q.value(1).toString());
    b.setPlafond(q.value(2).toDouble());
    return b;
}
} // namespace

GestionnaireBudgets::GestionnaireBudgets(const IAgregateurTransactions *agregateur)
    : m_agregateur(agregateur)
{
}

bool GestionnaireBudgets::valider(const Budget &b) const
{
    if (b.getNom().trimmed().isEmpty()) {
        m_erreur = "Le nom du budget est obligatoire.";
        return false;
    }
    if (b.getPlafond() <= 0.0) {
        m_erreur = "Le plafond doit être strictement positif.";
        return false;
    }
    if (b.getCategorieIds().isEmpty()) {
        m_erreur = "Choisissez au moins une catégorie.";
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
    q.prepare("INSERT INTO budget (nom, plafond) VALUES (?, ?)");
    q.addBindValue(b.getNom().trimmed());
    q.addBindValue(b.getPlafond());
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        db.rollback();
        return false;
    }
    const int nouvelId = q.lastInsertId().toInt();

    if (!enregistrerLiens(nouvelId, b.getCategorieIds())) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        m_erreur = db.lastError().text();
        db.rollback();
        return false;
    }
    b.setId(nouvelId);
    return true;
}

bool GestionnaireBudgets::modifier(const Budget &b)
{
    if (b.getId() < 0) {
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
    q.prepare("UPDATE budget SET nom = ?, plafond = ? WHERE id = ?");
    q.addBindValue(b.getNom().trimmed());
    q.addBindValue(b.getPlafond());
    q.addBindValue(b.getId());
    if (!q.exec() || !enregistrerLiens(b.getId(), b.getCategorieIds())) {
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
    // Les liens de budget_categorie partent avec le budget (ON DELETE CASCADE).
    QSqlQuery q;
    q.prepare("DELETE FROM budget WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        return false;
    }
    return true;
}

QList<Budget> GestionnaireBudgets::tous() const
{
    QList<Budget> liste;
    QSqlQuery q("SELECT id, nom, plafond FROM budget ORDER BY nom COLLATE NOCASE");
    while (q.next())
        liste.append(depuisRequete(q));
    for (Budget &b : liste)               // après la boucle : pas de curseurs imbriqués
        b.setCategorieIds(chargerLiens(b.getId()));
    return liste;
}

std::optional<Budget> GestionnaireBudgets::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, nom, plafond FROM budget WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        Budget b = depuisRequete(q);
        b.setCategorieIds(chargerLiens(b.getId()));
        return b;
    }
    return std::nullopt;
}

// B4 : lecture des transactions via les catégories visées, sur le mois demandé.
// Seules les dépenses comptent dans la consommation.
double GestionnaireBudgets::consommation(const Budget &b, int mois, int annee) const
{
    if (!m_agregateur)
        return 0.0;
    const QDate debut(annee, mois, 1);
    if (!debut.isValid())
        return 0.0;
    FiltreTransaction f;
    f.dateDebut    = debut;
    f.dateFin      = debut.addMonths(1).addDays(-1);
    f.type         = static_cast<int>(TypeTransaction::Depense);
    f.categorieIds = b.getCategorieIds();
    return m_agregateur->somme(f);
}

double GestionnaireBudgets::pourcentage(const Budget &b, int mois, int annee) const
{
    return b.getPlafond() > 0.0 ? consommation(b, mois, annee) / b.getPlafond() * 100.0 : 0.0;
}

// B5 : même lecture que B4, avec un seuil.
bool GestionnaireBudgets::plafondDepasse(const Budget &b, int mois, int annee) const
{
    return consommation(b, mois, annee) > b.getPlafond();
}

QList<AlerteBudget> GestionnaireBudgets::alertesAvant(int categorieId, double montant, const QDate &date,
                                                     double dejaCompte) const
{
    QList<AlerteBudget> alertes;
    for (const Budget &b : tous()) {
        if (!b.getCategorieIds().contains(categorieId))
            continue;
        const double avant = consommation(b, date.month(), date.year()) - dejaCompte;
        const double apres = avant + montant;
        if (apres > b.getPlafond()) {
            AlerteBudget a;
            a.nom = b.getNom();
            a.plafond = b.getPlafond();
            a.avant = avant;
            a.apres = apres;
            alertes << a;
        }
    }
    return alertes;
}
