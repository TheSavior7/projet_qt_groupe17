
#ifndef GESTIONNAIRETRANSACTION_H
#define GESTIONNAIRETRANSACTION_H

#include <QList>
#include "Transaction.h"

class GestionCompte;

class GestionnaireTransaction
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

    QList<Transaction> filtreTransaction(
        int compteId,
        int categorieId,
        QString libelle,
        QDate date,
        double montant,
        TypeTransaction type,
        bool filtrerType = true
    ) const;
};

#endif
