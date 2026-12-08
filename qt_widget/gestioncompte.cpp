#include "gestioncompte.h"
#include "TypeTransaction.h"
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Compte depuisRequete(const QSqlQuery &q)
{
    Compte c;
    c.setId(q.value(0).toInt());
    c.setNom(q.value(1).toString());
    c.setType(static_cast<TypeCompte>(q.value(2).toInt()));
    c.setSoldeInitial(q.value(3).toDouble());
    c.setPosition(q.value(4).toInt());
    return c;
}
} // namespace

GestionCompte::GestionCompte()
{
}

bool GestionCompte::ajouterCompte(Compte &compte)
{
    if (!compte.estValide()) {
        m_erreur = "Renseignez un nom et un solde initial positif ou nul.";
        return false;
    }

    // Le nouveau compte se place après tous les autres
    QSqlQuery nombre;
    nombre.prepare("SELECT COUNT(*) FROM compte");
    if (!nombre.exec() || !nombre.next()) {
        m_erreur = "Impossible de compter les comptes enregistrés.";
        return false;
    }
    const int position = nombre.value(0).toInt();

    QSqlQuery q;
    q.prepare("INSERT INTO compte (nom, type, solde_initial, position) VALUES (?, ?, ?, ?)");
    q.addBindValue(compte.getNom().trimmed());
    q.addBindValue(static_cast<int>(compte.getType()));
    q.addBindValue(compte.getSoldeInitial());
    q.addBindValue(position);
    if (!q.exec()) {
        m_erreur = "Enregistrement du compte impossible : " + q.lastError().text();
        return false;
    }

    compte.setId(q.lastInsertId().toInt());
    compte.setPosition(position);
    return true;
}

QList<Compte> GestionCompte::consulterComptes() const
{
    QList<Compte> liste;
    QSqlQuery q("SELECT id, nom, type, solde_initial, position FROM compte ORDER BY position, id");
    while (q.next())
        liste.append(depuisRequete(q));
    return liste;
}

std::optional<Compte> GestionCompte::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, nom, type, solde_initial, position FROM compte WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return depuisRequete(q);
    return std::nullopt;
}

bool GestionCompte::modifierCompte(const Compte &compte)
{
    if (compte.getId() <= 0) {
        m_erreur = "Compte inconnu.";
        return false;
    }
    if (!compte.estValide()) {
        m_erreur = "Renseignez un nom et un solde initial positif ou nul.";
        return false;
    }

    QSqlQuery q;
    q.prepare("UPDATE compte SET nom = ?, type = ?, solde_initial = ? WHERE id = ?");
    q.addBindValue(compte.getNom().trimmed());
    q.addBindValue(static_cast<int>(compte.getType()));
    q.addBindValue(compte.getSoldeInitial());
    q.addBindValue(compte.getId());
    if (!q.exec()) {
        m_erreur = "Modification du compte impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

bool GestionCompte::supprimerCompte(int id)
{
    if (id <= 0) {
        m_erreur = "Compte inconnu.";
        return false;
    }

    // Une transaction orpheline n'a pas de sens, et la clé étrangère le refuserait de toute façon
    const int nb = nombreTransactions(id);
    if (nb > 0) {
        m_erreur = QString("Ce compte a encore %1 transaction(s). Supprimez-les ou déplacez-les "
                           "avant de supprimer le compte.").arg(nb);
        return false;
    }

    QSqlQuery q;
    q.prepare("DELETE FROM compte WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = "Suppression du compte impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

bool GestionCompte::deplacerCompte(int id, int sens)
{
    if (sens != -1 && sens != 1) {
        m_erreur = "Le sens du déplacement doit valoir -1 pour monter ou +1 pour descendre.";
        return false;
    }

    // L'ordre affiché est celui de consulterComptes, le voisin est donc le précédent ou le suivant
    const QList<Compte> liste = consulterComptes();
    int index = -1;
    for (int i = 0; i < liste.size(); i++) {
        if (liste[i].getId() == id) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        m_erreur = "Le compte à déplacer n'existe pas.";
        return false;
    }

    const int voisin = index + sens;
    if (voisin < 0 || voisin >= liste.size())
        return false;   // déjà en bout de liste, ce n'est pas une erreur

    QSqlDatabase bd = QSqlDatabase::database();
    if (!bd.transaction()) {
        m_erreur = "Impossible de démarrer la transaction SQL : " + bd.lastError().text();
        return false;
    }

    // Les deux positions s'échangent, en une seule transaction pour ne pas laisser la liste à moitié bouleversée
    QSqlQuery premier;
    premier.prepare("UPDATE compte SET position = ? WHERE id = ?");
    premier.addBindValue(liste[voisin].getPosition());
    premier.addBindValue(liste[index].getId());
    if (!premier.exec()) {
        m_erreur = "Déplacement du compte impossible : " + premier.lastError().text();
        bd.rollback();
        return false;
    }

    QSqlQuery second;
    second.prepare("UPDATE compte SET position = ? WHERE id = ?");
    second.addBindValue(liste[index].getPosition());
    second.addBindValue(liste[voisin].getId());
    if (!second.exec()) {
        m_erreur = "Déplacement du compte impossible : " + second.lastError().text();
        bd.rollback();
        return false;
    }

    if (!bd.commit()) {
        m_erreur = "Validation du déplacement impossible : " + bd.lastError().text();
        bd.rollback();
        return false;
    }
    return true;
}

int GestionCompte::nombreTransactions(int compteId) const
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM transaction_ WHERE compte_id = ?");
    q.addBindValue(compteId);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

double GestionCompte::solde(int compteId) const
{
    // Un seul passage : le solde initial du compte plus ses mouvements.
    // LEFT JOIN garde le compte sans transaction, COALESCE remplace alors la somme vide par zéro.
    QSqlQuery q;
    q.prepare("SELECT c.solde_initial"
              " + COALESCE(SUM(CASE t.type WHEN ? THEN t.montant ELSE -t.montant END), 0)"
              " FROM compte c LEFT JOIN transaction_ t ON t.compte_id = c.id"
              " WHERE c.id = ?"
              " GROUP BY c.id");
    q.addBindValue(static_cast<int>(TypeTransaction::Revenu));
    q.addBindValue(compteId);
    if (!q.exec()) {
        m_erreur = "Impossible de calculer le solde de ce compte : " + q.lastError().text();
        return 0.0;
    }
    if (!q.next()) {
        m_erreur = "Le compte demandé n'existe pas.";
        return 0.0;
    }
    return q.value(0).toDouble();
}

double GestionCompte::totalActifs() const
{
    // Les soldes initiaux et les mouvements sont additionnés séparément :
    // joints ensemble, un compte à plusieurs transactions compterait son solde initial autant de fois
    QSqlQuery q;
    q.prepare("SELECT (SELECT COALESCE(SUM(solde_initial), 0) FROM compte)"
              " + (SELECT COALESCE(SUM(CASE type WHEN ? THEN montant ELSE -montant END), 0)"
              " FROM transaction_)");
    q.addBindValue(static_cast<int>(TypeTransaction::Revenu));
    if (!q.exec() || !q.next()) {
        m_erreur = "Impossible de calculer le total des actifs.";
        return 0.0;
    }
    return q.value(0).toDouble();
}
