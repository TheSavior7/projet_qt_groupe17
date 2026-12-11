#ifndef GESTIONNAIRETRANSACTION_H
#define GESTIONNAIRETRANSACTION_H

#include <QList>
#include <QString>
#include <QStringList>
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
    bool supprimerTransaction(int id);                          // un virement part avec son autre moitié
    std::optional<Transaction> trouver(int id) const;

    QList<Transaction> rechercher(const FiltreTransaction &filtre) const;   // plus récentes d'abord
    QList<Transaction> consulterTransactions(int compteId) const;

    // Virement d'un compte à l'autre : une dépense sur la source, un revenu sur la destination,
    // liés l'un à l'autre et rangés dans les deux catégories réservées
    bool enregistrerVirement(int source, int destination, double montant, const QDate &date,
                             const QString &description, int categorieEmis, int categorieRecu);

    // Saisie assistée : les descriptions déjà tapées, et la catégorie qui revient le plus pour l'une d'elles
    QStringList descriptionsConnues() const;
    int dernierId() const;   // la dernière transaction enregistrée, pour l'historique d'annulation
    int categorieHabituelle(const QString &description, TypeTransaction type) const;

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
