#include "GestionnaireObjectifs.h"
#include "GestionCompte.h"
#include "Simulateur.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
Objectif depuisRequete(const QSqlQuery &q)
{
    Objectif o;
    o.setId(q.value(0).toInt());
    o.setNom(q.value(1).toString());
    o.setCible(q.value(2).toDouble());
    o.setEcheance(QDate::fromString(q.value(3).toString(), Qt::ISODate));
    o.setCompteId(q.value(4).toInt());
    return o;
}
} // namespace

GestionnaireObjectifs::GestionnaireObjectifs(const GestionCompte *comptes)
    : m_comptes(comptes)
{
}

bool GestionnaireObjectifs::valider(const Objectif &o) const
{
    if (!o.estValide()) {
        m_erreur = "Renseignez un nom, un montant à atteindre, une date et un compte.";
        return false;
    }
    if (!m_comptes->trouver(o.getCompteId())) {
        m_erreur = "Le compte choisi n'existe pas.";
        return false;
    }
    return true;
}

bool GestionnaireObjectifs::creer(Objectif &o)
{
    if (!valider(o))
        return false;
    QSqlQuery q;
    q.prepare("INSERT INTO objectif (nom, cible, echeance, compte_id) VALUES (?, ?, ?, ?)");
    q.addBindValue(o.getNom().trimmed());
    q.addBindValue(o.getCible());
    q.addBindValue(o.getEcheance().toString(Qt::ISODate));
    q.addBindValue(o.getCompteId());
    if (!q.exec()) {
        m_erreur = "Enregistrement de l'objectif impossible : " + q.lastError().text();
        return false;
    }
    o.setId(q.lastInsertId().toInt());
    return true;
}

bool GestionnaireObjectifs::modifier(const Objectif &o)
{
    if (o.getId() <= 0) {
        m_erreur = "Objectif inconnu.";
        return false;
    }
    if (!valider(o))
        return false;
    QSqlQuery q;
    q.prepare("UPDATE objectif SET nom = ?, cible = ?, echeance = ?, compte_id = ? WHERE id = ?");
    q.addBindValue(o.getNom().trimmed());
    q.addBindValue(o.getCible());
    q.addBindValue(o.getEcheance().toString(Qt::ISODate));
    q.addBindValue(o.getCompteId());
    q.addBindValue(o.getId());
    if (!q.exec()) {
        m_erreur = "Modification de l'objectif impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

bool GestionnaireObjectifs::supprimer(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM objectif WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = "Suppression de l'objectif impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

QList<Objectif> GestionnaireObjectifs::tous() const
{
    QList<Objectif> liste;
    QSqlQuery q("SELECT id, nom, cible, echeance, compte_id FROM objectif ORDER BY echeance, id");
    while (q.next())
        liste.append(depuisRequete(q));
    return liste;
}

std::optional<Objectif> GestionnaireObjectifs::trouver(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, nom, cible, echeance, compte_id FROM objectif WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return depuisRequete(q);
    return std::nullopt;
}

double GestionnaireObjectifs::dejaReuni(const Objectif &o) const
{
    return qMax(0.0, m_comptes->solde(o.getCompteId()));
}

double GestionnaireObjectifs::pourcentage(const Objectif &o) const
{
    return qMin(100.0, dejaReuni(o) / o.getCible() * 100.0);
}

int GestionnaireObjectifs::moisRestants(const Objectif &o, const QDate &aujourdhui) const
{
    if (o.getEcheance() < aujourdhui)
        return 0;
    const int mois = (o.getEcheance().year() - aujourdhui.year()) * 12
                     + o.getEcheance().month() - aujourdhui.month();
    return qMax(1, mois);
}

double GestionnaireObjectifs::parMois(const Objectif &o, const QDate &aujourdhui) const
{
    const int mois = moisRestants(o, aujourdhui);
    if (mois == 0)
        return 0;
    return Simulateur::versementNecessaire(dejaReuni(o), o.getCible(), mois);
}
