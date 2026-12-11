#include "GestionnaireTransaction.h"
#include <QDate>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Transaction depuisRequete(const QSqlQuery &q)
{
    Transaction t(q.value(1).toInt(),                  // compte_id
                  q.value(2).toInt(),                  // categorie_id
                  q.value(3).toDouble(),               // montant
                  QDate::fromString(q.value(4).toString(), Qt::ISODate),
                  q.value(5).toString(),               // description, vide si NULL
                  static_cast<TypeTransaction>(q.value(6).toInt()));
    t.setId(q.value(0).toInt());
    t.setLienId(q.value(7).isNull() ? -1 : q.value(7).toInt());
    return t;
}
} // namespace

GestionnaireTransaction::GestionnaireTransaction()
{
}

// Le compte doit exister, et la catégorie doit exister et correspondre au type :
// la base ne sait pas vérifier cette seconde règle, elle est donc contrôlée ici.
bool GestionnaireTransaction::valider(const Transaction &t) const
{
    if (!t.estValide()) {
        m_erreur = "Renseignez un compte, une catégorie, un montant positif et une date valide.";
        return false;
    }

    QSqlQuery compte;
    compte.prepare("SELECT COUNT(*) FROM compte WHERE id = ?");
    compte.addBindValue(t.getCompteId());
    if (!compte.exec() || !compte.next()) {
        m_erreur = "Impossible de vérifier le compte dans la base.";
        return false;
    }
    if (compte.value(0).toInt() == 0) {
        m_erreur = "Le compte choisi n'existe pas.";
        return false;
    }

    QSqlQuery categorie;
    categorie.prepare("SELECT type FROM categorie WHERE id = ?");
    categorie.addBindValue(t.getCategorieId());
    if (!categorie.exec()) {
        m_erreur = "Impossible de vérifier la catégorie dans la base.";
        return false;
    }
    if (!categorie.next()) {
        m_erreur = "La catégorie choisie n'existe pas.";
        return false;
    }
    if (categorie.value(0).toInt() != static_cast<int>(t.getType())) {
        m_erreur = "Cette catégorie ne correspond pas au type de la transaction (revenu ou dépense).";
        return false;
    }

    return true;
}

bool GestionnaireTransaction::enregistrerTransaction(Transaction &transaction)
{
    if (!valider(transaction))
        return false;

    QSqlQuery q;
    q.prepare("INSERT INTO transaction_ (compte_id, categorie_id, montant, date, description, type)"
              " VALUES (?, ?, ?, ?, ?, ?)");
    q.addBindValue(transaction.getCompteId());
    q.addBindValue(transaction.getCategorieId());
    q.addBindValue(transaction.getMontant());
    q.addBindValue(transaction.getDate().toString(Qt::ISODate));
    q.addBindValue(transaction.getDescription().trimmed());
    q.addBindValue(static_cast<int>(transaction.getType()));
    if (!q.exec()) {
        m_erreur = "Enregistrement de la transaction impossible : " + q.lastError().text();
        return false;
    }

    transaction.setId(q.lastInsertId().toInt());
    return true;
}

bool GestionnaireTransaction::modifierTransaction(const Transaction &transaction)
{
    if (transaction.getId() <= 0) {
        m_erreur = "Transaction inconnue.";
        return false;
    }
    if (!valider(transaction))
        return false;
    const auto avant = trouver(transaction.getId());
    if (avant && avant->estVirement()) {
        m_erreur = "Un virement ne se modifie pas : supprimez-le puis refaites-le.";
        return false;
    }

    QSqlQuery q;
    q.prepare("UPDATE transaction_ SET compte_id = ?, categorie_id = ?, montant = ?, date = ?,"
              " description = ?, type = ? WHERE id = ?");
    q.addBindValue(transaction.getCompteId());
    q.addBindValue(transaction.getCategorieId());
    q.addBindValue(transaction.getMontant());
    q.addBindValue(transaction.getDate().toString(Qt::ISODate));
    q.addBindValue(transaction.getDescription().trimmed());
    q.addBindValue(static_cast<int>(transaction.getType()));
    q.addBindValue(transaction.getId());
    if (!q.exec()) {
        m_erreur = "Modification de la transaction impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

bool GestionnaireTransaction::supprimerTransaction(int id)
{
    if (id <= 0) {
        m_erreur = "Transaction inconnue.";
        return false;
    }

    // Supprimer une moitié de virement sans l'autre fausserait les deux soldes
    const auto t = trouver(id);
    QSqlQuery q;
    q.prepare("DELETE FROM transaction_ WHERE id = ? OR (id = ? AND ? > 0)");
    q.addBindValue(id);
    q.addBindValue(t ? t->getLienId() : -1);
    q.addBindValue(t ? t->getLienId() : -1);
    if (!q.exec()) {
        m_erreur = "Suppression de la transaction impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

std::optional<Transaction> GestionnaireTransaction::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, compte_id, categorie_id, montant, date, description, type, lien_id"
              " FROM transaction_ WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return depuisRequete(q);
    return std::nullopt;
}

QList<Transaction> GestionnaireTransaction::rechercher(const FiltreTransaction &filtre) const
{
    QList<Transaction> liste;

    QSqlQuery q;
    q.prepare("SELECT id, compte_id, categorie_id, montant, date, description, type, lien_id"
              " FROM transaction_" + filtre.clauseWhere() + " ORDER BY date DESC, id DESC");
    filtre.lierValeurs(q);
    if (!q.exec()) {
        m_erreur = "Recherche des transactions impossible : " + q.lastError().text();
        return liste;
    }

    while (q.next())
        liste.append(depuisRequete(q));
    return liste;
}

QList<Transaction> GestionnaireTransaction::consulterTransactions(int compteId) const
{
    FiltreTransaction filtre;
    filtre.compteId = compteId;
    return rechercher(filtre);
}

double GestionnaireTransaction::total(const FiltreTransaction &filtre) const
{
    QSqlQuery requete;
    requete.prepare("SELECT COALESCE(SUM(montant), 0) FROM transaction_" + filtre.clauseWhere());
    filtre.lierValeurs(requete);
    if (!requete.exec() || !requete.next())
        return 0.0;
    return requete.value(0).toDouble();
}

double GestionnaireTransaction::somme(const FiltreTransaction &filtre) const
{
    return total(filtre);
}

bool GestionnaireTransaction::enregistrerVirement(int source, int destination, double montant,
                                                  const QDate &date, const QString &description,
                                                  int categorieEmis, int categorieRecu)
{
    if (source == destination) {
        m_erreur = "Choisissez deux comptes différents.";
        return false;
    }
    const QString texte = description.trimmed().isEmpty() ? "Virement" : description.trimmed();
    Transaction sortie(source, categorieEmis, montant, date, texte, TypeTransaction::Depense);
    Transaction entree(destination, categorieRecu, montant, date, texte, TypeTransaction::Revenu);
    if (!valider(sortie) || !valider(entree))
        return false;

    // Les deux moitiés ou rien
    QSqlDatabase bd = QSqlDatabase::database();
    bd.transaction();
    if (!enregistrerTransaction(sortie) || !enregistrerTransaction(entree)) {
        bd.rollback();
        return false;
    }
    QSqlQuery lien;
    lien.prepare("UPDATE transaction_ SET lien_id = CASE id WHEN ? THEN ? ELSE ? END WHERE id IN (?, ?)");
    lien.addBindValue(sortie.getId());
    lien.addBindValue(entree.getId());
    lien.addBindValue(sortie.getId());
    lien.addBindValue(sortie.getId());
    lien.addBindValue(entree.getId());
    if (!lien.exec()) {
        m_erreur = "Liaison du virement impossible : " + lien.lastError().text();
        bd.rollback();
        return false;
    }
    if (!bd.commit()) {
        m_erreur = "Validation du virement impossible : " + bd.lastError().text();
        bd.rollback();
        return false;
    }
    return true;
}

QStringList GestionnaireTransaction::descriptionsConnues() const
{
    // Les plus fréquentes d'abord : ce sont celles qu'on retape
    QStringList liste;
    QSqlQuery q("SELECT description FROM transaction_ WHERE lien_id IS NULL AND description <> ''"
                " GROUP BY description COLLATE NOCASE ORDER BY COUNT(*) DESC, MAX(date) DESC");
    while (q.next())
        liste << q.value(0).toString();
    return liste;
}

int GestionnaireTransaction::categorieHabituelle(const QString &description, TypeTransaction type) const
{
    if (description.trimmed().isEmpty())
        return -1;
    QSqlQuery q;
    q.prepare("SELECT categorie_id FROM transaction_"
              " WHERE description = ? COLLATE NOCASE AND type = ? AND lien_id IS NULL"
              " GROUP BY categorie_id ORDER BY COUNT(*) DESC, MAX(date) DESC LIMIT 1");
    q.addBindValue(description.trimmed());
    q.addBindValue(static_cast<int>(type));
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return -1;
}

int GestionnaireTransaction::dernierId() const
{
    QSqlQuery q("SELECT COALESCE(MAX(id), 0) FROM transaction_");
    return q.next() ? q.value(0).toInt() : 0;
}
