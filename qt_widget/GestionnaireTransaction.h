
#ifndef GESTIONNAIRETRANSACTION_H
#define GESTIONNAIRETRANSACTION_H

#include <QList>
#include "Transaction.h"
#include "FiltreTransaction.h"
#include "IAgregateurTransactions.h"

class GestionCompte;

class GestionnaireTransaction : public IAgregateurTransactions
{
private:
    QList<Transaction> transactions;
    GestionCompte *gestionnaireComptes;

    bool compteExiste(int compteId) const;

public:
    GestionnaireTransaction();

    void definirGestionCompte(GestionCompte *gestionnaire);

    bool enregistrerTransaction(Transaction transaction);

    bool supprimerTransaction(Transaction transaction);

    QList<Transaction> consulterTransactions(int compteId) const;

    QList<Transaction> filtreTransaction(int compteId, int categorieId, QString libelle, QDate date, double montant, TypeTransaction type, bool filtrerType = true) const;
    bool modifierTransaction(Transaction transaction);

    // Somme des montants des transactions qui passent le filtre, lue dans la base.
    // Solde d'un compte, consommation d'un budget, total d'une catégorie : tout passe par ici.
    double total(const FiltreTransaction &filtre) const;
    double somme(const FiltreTransaction &filtre) const override;
};

#endif
