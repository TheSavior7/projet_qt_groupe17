
#include "GestionnaireTransaction.h"
#include "gestioncompte.h"
#include <QDate>
#include <QSqlQuery>
#include <QVariant>

GestionnaireTransaction::GestionnaireTransaction()
{
    gestionnaireComptes = nullptr;
}

void GestionnaireTransaction::definirGestionCompte(GestionCompte *gestionnaire)
{
    gestionnaireComptes = gestionnaire;
}

bool GestionnaireTransaction::compteExiste(int compteId) const
{
    if (gestionnaireComptes == nullptr || compteId <= 0)
        return false;

    QList<Compte> comptes = gestionnaireComptes->consulterComptes();

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getId() == compteId)
            return true;
    }

    return false;
}

bool GestionnaireTransaction::enregistrerTransaction(Transaction transaction)
{
    if (transaction.getId() <= 0 ||
        transaction.getCompteId() <= 0 ||
        transaction.getCategorieId() <= 0 ||
        transaction.getMontant() <= 0 ||
        !transaction.getDate().isValid() ||
        transaction.getDate() > QDate::currentDate())
        return false;

    if (transaction.getType() != TypeTransaction::Revenu &&
        transaction.getType() != TypeTransaction::Depense)
        return false;

    if (!compteExiste(transaction.getCompteId()))
        return false;

    for (int i = 0; i < transactions.size(); i++)
    {
        if (transactions[i].getId() == transaction.getId())
            return false;
    }

    transactions.append(transaction);
    return true;
}

bool GestionnaireTransaction::supprimerTransaction(Transaction transaction)
{
    if (transaction.getId() <= 0)
        return false;

    for (int i = 0; i < transactions.size(); i++)
    {
        if (transactions[i].getId() == transaction.getId())
        {
            transactions.removeAt(i);
            return true;
        }
    }

    return false;
}

QList<Transaction> GestionnaireTransaction::consulterTransactions(int compteId) const
{
    QList<Transaction> resultat;

    if (compteId <= 0)
        return resultat;

    for (int i = 0; i < transactions.size(); i++)
    {
        if (transactions[i].getCompteId() == compteId)
            resultat.append(transactions[i]);
    }

    return resultat;
}

QList<Transaction> GestionnaireTransaction::filtreTransaction(
    int compteId,
    int categorieId,
    QString libelle,
    QDate date,
    double montant,
    TypeTransaction type,
    bool filtrerType) const
{
    QList<Transaction> resultat;
    QString recherche = libelle.trimmed();

    for (int i = 0; i < transactions.size(); i++)
    {
        const Transaction &t = transactions[i];
        bool correspond = true;

        if (compteId > 0 && t.getCompteId() != compteId)
            correspond = false;

        if (correspond && categorieId > 0 && t.getCategorieId() != categorieId)
            correspond = false;

        if (correspond && !recherche.isEmpty() &&
            !t.getDescription().contains(recherche, Qt::CaseInsensitive))
            correspond = false;

        if (correspond && date.isValid() && t.getDate() != date)
            correspond = false;

        if (correspond && montant > 0 && t.getMontant() != montant)
            correspond = false;

        if (correspond && filtrerType && t.getType() != type)
            correspond = false;

        if (correspond)
            resultat.append(t);
    }

    return resultat;
}

bool GestionnaireTransaction::modifierTransaction(Transaction transaction)
{
    if (transaction.getId() <= 0 ||
        transaction.getCompteId() <= 0 ||
        transaction.getCategorieId() <= 0 ||
        transaction.getMontant() <= 0 ||
        !transaction.getDate().isValid() ||
        transaction.getDate() > QDate::currentDate())
        return false;

    if (transaction.getType() != TypeTransaction::Revenu &&
        transaction.getType() != TypeTransaction::Depense)
        return false;

    if (!compteExiste(transaction.getCompteId()))
        return false;

    for (int i = 0; i < transactions.size(); i++)
    {
        if (transactions[i].getId() == transaction.getId())
        {
            transactions[i] = transaction;
            return true;
        }
    }

    return false;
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
