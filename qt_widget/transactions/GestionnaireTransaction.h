#ifndef GESTIONNAIRETRANSACTION_H
#define GESTIONNAIRETRANSACTION_H

#include <QList>
#include <QString>
#include <optional>
#include "Transaction.h"
#include "FiltreTransaction.h"
#include "IAgregateurTransactions.h"

// Transactions lues et écrites dans la table transaction_.
// Utilise la connexion par défaut ouverte par BaseDeDonnees.
class GestionnaireTransaction : public IAgregateurTransactions
{
public:
    GestionnaireTransaction();

    bool enregistrerTransaction(Transaction &transaction);      // remplit transaction.id
    bool modifierTransaction(const Transaction &transaction);
    bool supprimerTransaction(int id);
    std::optional<Transaction> trouver(int id) const;

    QList<Transaction> rechercher(const FiltreTransaction &filtre) const;   // plus récentes d'abord
    QList<Transaction> consulterTransactions(int compteId) const;

    // Somme des montants des transactions qui passent le filtre, lue dans la base.
    // Solde d'un compte, consommation d'un budget, total d'une catégorie : tout passe par ici.
    double total(const FiltreTransaction &filtre) const;
    double somme(const FiltreTransaction &filtre) const override;

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Transaction &t) const;

    mutable QString m_erreur;
};

#endif // GESTIONNAIRETRANSACTION_H
