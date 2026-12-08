#include "GestionnaireCategories.h"
#include <QColor>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
// Table et colonne des transactions.
const char *TABLE_TRANSACTIONS = "transaction_";
const char *COL_CATEGORIE      = "categorie_id";

QString messageSql(const QSqlQuery &q)
{
    const QString texte = q.lastError().text();
    if (texte.contains("UNIQUE", Qt::CaseInsensitive))
        return "Une catégorie porte déjà ce nom.";
    return texte;
}

Categorie depuisRequete(const QSqlQuery &q)
{
    Categorie c;
    c.setId(q.value(0).toInt());
    c.setNom(q.value(1).toString());
    c.setType(static_cast<TypeTransaction>(q.value(2).toInt()));
    c.setCouleur(q.value(3).toString());
    return c;
}
} // namespace

GestionnaireCategories::GestionnaireCategories(const IAgregateurTransactions *agregateur)
    : m_agregateur(agregateur)
{
}

bool GestionnaireCategories::valider(const Categorie &c) const
{
    if (c.getNom().trimmed().isEmpty()) {
        m_erreur = "Le nom de la catégorie est obligatoire.";
        return false;
    }
    if (!QColor::isValidColor(c.getCouleur())) {
        m_erreur = "La couleur n'est pas valide.";
        return false;
    }
    return true;
}

bool GestionnaireCategories::creer(Categorie &c)
{
    if (!valider(c))
        return false;
    QSqlQuery q;
    q.prepare("INSERT INTO categorie (nom, type, couleur) VALUES (?, ?, ?)");
    q.addBindValue(c.getNom().trimmed());
    q.addBindValue(static_cast<int>(c.getType()));
    q.addBindValue(c.getCouleur());
    if (!q.exec()) {
        m_erreur = messageSql(q);
        return false;
    }
    c.setId(q.lastInsertId().toInt());
    return true;
}

bool GestionnaireCategories::modifier(const Categorie &c)
{
    if (c.getId() < 0) {
        m_erreur = "Catégorie inconnue.";
        return false;
    }
    if (!valider(c))
        return false;
    QSqlQuery q;
    q.prepare("UPDATE categorie SET nom = ?, type = ?, couleur = ? WHERE id = ?");
    q.addBindValue(c.getNom().trimmed());
    q.addBindValue(static_cast<int>(c.getType()));
    q.addBindValue(c.getCouleur());
    q.addBindValue(c.getId());
    if (!q.exec()) {
        m_erreur = messageSql(q);
        return false;
    }
    return true;
}

// K3 : RÈGLE PROVISOIRE en attendant la décision de groupe.
// On refuse de supprimer une catégorie encore utilisée. Quand le groupe aura
// tranché (réaffecter à "Sans catégorie", supprimer en cascade...), c'est ici
// qu'on le code.
bool GestionnaireCategories::supprimer(int id)
{
    const int nbTransactions = nombreTransactions(id);
    const int nbBudgets      = nombreBudgets(id);
    if (nbTransactions > 0 || nbBudgets > 0) {
        m_erreur = QString("Suppression impossible : %1 transaction(s) et %2 budget(s) "
                           "utilisent cette catégorie.")
                       .arg(nbTransactions).arg(nbBudgets);
        return false;
    }
    QSqlQuery q;
    q.prepare("DELETE FROM categorie WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = messageSql(q);
        return false;
    }
    return true;
}

QList<Categorie> GestionnaireCategories::toutes() const
{
    QList<Categorie> liste;
    QSqlQuery q("SELECT id, nom, type, couleur FROM categorie ORDER BY nom COLLATE NOCASE");
    while (q.next())
        liste.append(depuisRequete(q));
    return liste;
}

std::optional<Categorie> GestionnaireCategories::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, nom, type, couleur FROM categorie WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return depuisRequete(q);
    return std::nullopt;
}

double GestionnaireCategories::totalParCategorie(int id, const QDate &debut, const QDate &fin) const
{
    if (!m_agregateur)
        return 0.0;
    const auto cat = trouver(id);
    if (!cat)
        return 0.0;

    FiltreTransaction f;
    f.dateDebut    = debut;
    f.dateFin      = fin;
    f.type         = static_cast<int>(cat->getType());
    f.categorieIds = {id};
    return m_agregateur->somme(f);
}

int GestionnaireCategories::nombreTransactions(int id) const
{
    QSqlQuery q;
    q.prepare(QString("SELECT COUNT(*) FROM %1 WHERE %2 = ?")
                  .arg(TABLE_TRANSACTIONS, COL_CATEGORIE));
    q.addBindValue(id);
    // Si la table n'existe pas encore (test autonome), on considère 0.
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

int GestionnaireCategories::nombreBudgets(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM budget_categorie WHERE categorie_id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}
