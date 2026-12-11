#include "GestionnaireEcheances.h"
#include "GestionnaireTransaction.h"
#include "Transaction.h"
#include <QHash>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <algorithm>

namespace {
Echeance depuisRequete(const QSqlQuery &q)
{
    Echeance e;
    e.setId(q.value(0).toInt());
    e.setCompteId(q.value(1).toInt());
    e.setCategorieId(q.value(2).toInt());
    e.setMontant(q.value(3).toDouble());
    e.setDescription(q.value(4).toString());
    e.setType(static_cast<TypeTransaction>(q.value(5).toInt()));
    e.setFrequence(static_cast<Frequence>(q.value(6).toInt()));
    e.setProchaineDate(QDate::fromString(q.value(7).toString(), Qt::ISODate));
    e.setActive(q.value(8).toInt() != 0);
    return e;
}

const char *colonnes = "SELECT id, compte_id, categorie_id, montant, description, type, frequence,"
                       " prochaine_date, active FROM echeance";

// Au-delà, une date de départ très ancienne créerait des centaines de lignes d'un coup
const int maximumParEcheance = 120;
} // namespace

GestionnaireEcheances::GestionnaireEcheances(GestionnaireTransaction *transactions)
    : m_transactions(transactions)
{
}

bool GestionnaireEcheances::valider(const Echeance &e) const
{
    if (!e.estValide()) {
        m_erreur = "Renseignez un compte, une catégorie, un montant positif et une date valide.";
        return false;
    }
    QSqlQuery categorie;
    categorie.prepare("SELECT type, interne FROM categorie WHERE id = ?");
    categorie.addBindValue(e.getCategorieId());
    if (!categorie.exec() || !categorie.next()) {
        m_erreur = "La catégorie choisie n'existe pas.";
        return false;
    }
    if (categorie.value(0).toInt() != static_cast<int>(e.getType())) {
        m_erreur = "Cette catégorie ne correspond pas au type choisi (revenu ou dépense).";
        return false;
    }
    if (categorie.value(1).toInt() != 0) {
        m_erreur = "Les catégories des virements ne servent pas aux échéances.";
        return false;
    }
    return true;
}

bool GestionnaireEcheances::creer(Echeance &e)
{
    if (!valider(e))
        return false;
    QSqlQuery q;
    q.prepare("INSERT INTO echeance (compte_id, categorie_id, montant, description, type, frequence,"
              " prochaine_date, active) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
    q.addBindValue(e.getCompteId());
    q.addBindValue(e.getCategorieId());
    q.addBindValue(e.getMontant());
    q.addBindValue(e.getDescription().trimmed());
    q.addBindValue(static_cast<int>(e.getType()));
    q.addBindValue(static_cast<int>(e.getFrequence()));
    q.addBindValue(e.getProchaineDate().toString(Qt::ISODate));
    q.addBindValue(e.estActive() ? 1 : 0);
    if (!q.exec()) {
        m_erreur = "Enregistrement de l'échéance impossible : " + q.lastError().text();
        return false;
    }
    e.setId(q.lastInsertId().toInt());
    return true;
}

bool GestionnaireEcheances::modifier(const Echeance &e)
{
    if (e.getId() <= 0) {
        m_erreur = "Échéance inconnue.";
        return false;
    }
    if (!valider(e))
        return false;
    QSqlQuery q;
    q.prepare("UPDATE echeance SET compte_id = ?, categorie_id = ?, montant = ?, description = ?,"
              " type = ?, frequence = ?, prochaine_date = ?, active = ? WHERE id = ?");
    q.addBindValue(e.getCompteId());
    q.addBindValue(e.getCategorieId());
    q.addBindValue(e.getMontant());
    q.addBindValue(e.getDescription().trimmed());
    q.addBindValue(static_cast<int>(e.getType()));
    q.addBindValue(static_cast<int>(e.getFrequence()));
    q.addBindValue(e.getProchaineDate().toString(Qt::ISODate));
    q.addBindValue(e.estActive() ? 1 : 0);
    q.addBindValue(e.getId());
    if (!q.exec()) {
        m_erreur = "Modification de l'échéance impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

bool GestionnaireEcheances::supprimer(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM echeance WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = "Suppression de l'échéance impossible : " + q.lastError().text();
        return false;
    }
    return true;
}

QList<Echeance> GestionnaireEcheances::toutes() const
{
    QList<Echeance> liste;
    QSqlQuery q(QString(colonnes) + " ORDER BY active DESC, prochaine_date, id");
    while (q.next())
        liste.append(depuisRequete(q));
    return liste;
}

std::optional<Echeance> GestionnaireEcheances::trouver(int id) const
{
    QSqlQuery q;
    q.prepare(QString(colonnes) + " WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return depuisRequete(q);
    return std::nullopt;
}

int GestionnaireEcheances::appliquer(const QDate &aujourdhui)
{
    int creees = 0;
    for (Echeance e : toutes()) {
        if (!e.estActive() || e.getProchaineDate() > aujourdhui)
            continue;

        // Les transactions d'une échéance et sa nouvelle date vont ensemble : tout ou rien
        QSqlDatabase bd = QSqlDatabase::database();
        bd.transaction();
        int ajoutees = 0;
        bool reussite = true;
        while (e.getProchaineDate() <= aujourdhui && ajoutees < maximumParEcheance) {
            Transaction t(e.getCompteId(), e.getCategorieId(), e.getMontant(), e.getProchaineDate(),
                          e.getDescription(), e.getType());
            if (!m_transactions->enregistrerTransaction(t)) {
                m_erreur = m_transactions->derniereErreur();
                reussite = false;
                break;
            }
            e.setProchaineDate(e.dateSuivante(e.getProchaineDate()));
            ajoutees++;
        }
        if (reussite && modifier(e) && bd.commit()) {
            creees += ajoutees;
        } else {
            bd.rollback();
        }
    }
    return creees;
}

QList<Recurrence> GestionnaireEcheances::detecter(const QDate &aujourdhui) const
{
    // Les descriptions déjà couvertes par une échéance ne sont plus proposées
    QSet<QString> dejaPrevues;
    for (const Echeance &e : toutes())
        dejaPrevues.insert(e.getDescription().trimmed().toLower());

    struct Occurrence { QDate date; double montant; int compte; int categorie; };
    QHash<QString, QList<Occurrence>> groupes;
    QHash<QString, QString> nomAffiche;

    QSqlQuery q;
    q.prepare("SELECT description, date, montant, compte_id, categorie_id FROM transaction_"
              " WHERE type = ? AND lien_id IS NULL AND description <> '' AND date >= ? AND date <= ?");
    q.addBindValue(static_cast<int>(TypeTransaction::Depense));
    q.addBindValue(aujourdhui.addMonths(-6).toString(Qt::ISODate));
    q.addBindValue(aujourdhui.toString(Qt::ISODate));
    if (!q.exec())
        return {};
    while (q.next()) {
        const QString description = q.value(0).toString().trimmed();
        const QString cle = description.toLower();
        groupes[cle].append({ QDate::fromString(q.value(1).toString(), Qt::ISODate), q.value(2).toDouble(),
                              q.value(3).toInt(), q.value(4).toInt() });
        nomAffiche.insert(cle, description);
    }

    QList<Recurrence> resultats;
    for (auto it = groupes.constBegin(); it != groupes.constEnd(); ++it) {
        if (dejaPrevues.contains(it.key()) || it.value().size() < 3)
            continue;

        QList<double> montants;
        for (const Occurrence &o : it.value())
            montants << o.montant;
        std::sort(montants.begin(), montants.end());
        const double mediane = montants[montants.size() / 2];

        // Seules les occurrences proches de la médiane comptent, et une seule par mois
        QSet<int> mois;
        QHash<int, int> comptes;
        QHash<int, int> categories;
        QDate derniere;
        for (const Occurrence &o : it.value()) {
            if (qAbs(o.montant - mediane) > mediane * 0.05)
                continue;
            mois.insert(o.date.year() * 12 + o.date.month());
            comptes[o.compte]++;
            categories[o.categorie]++;
            if (!derniere.isValid() || o.date > derniere)
                derniere = o.date;
        }
        if (mois.size() < 3)
            continue;

        auto plusFrequent = [](const QHash<int, int> &compteur) {
            int meilleur = -1;
            int nombre = 0;
            for (auto c = compteur.constBegin(); c != compteur.constEnd(); ++c) {
                if (c.value() > nombre) {
                    meilleur = c.key();
                    nombre = c.value();
                }
            }
            return meilleur;
        };

        Recurrence r;
        r.description = nomAffiche.value(it.key());
        r.compteId = plusFrequent(comptes);
        r.categorieId = plusFrequent(categories);
        r.montant = mediane;
        r.occurrences = mois.size();
        r.derniereDate = derniere;
        resultats.append(r);
    }

    std::sort(resultats.begin(), resultats.end(),
              [](const Recurrence &a, const Recurrence &b) { return a.montant > b.montant; });
    return resultats;
}

double GestionnaireEcheances::fluxPrevus(const QDate &apres, const QDate &jusqua) const
{
    double total = 0;
    for (const Echeance &e : toutes()) {
        if (!e.estActive())
            continue;
        for (QDate d = e.getProchaineDate(); d.isValid() && d <= jusqua; d = e.dateSuivante(d)) {
            if (d > apres)
                total += e.getType() == TypeTransaction::Revenu ? e.getMontant() : -e.getMontant();
        }
    }
    return total;
}
