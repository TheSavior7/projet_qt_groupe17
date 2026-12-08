#ifndef GESTIONCOMPTE_H
#define GESTIONCOMPTE_H
#include <QList>
#include "compte.h"

class GestionnaireTransaction;

class GestionCompte
{
private:
    QList<Compte> comptes;
    GestionnaireTransaction *gestionnaireTransactions;

public:
    GestionCompte();
    void definirGestionnaireTransactions(GestionnaireTransaction *gestionnaire);

    bool ajouterCompte(Compte compte);

    QList<Compte> consulterComptes() const;

    bool modifierCompte(Compte compte);

    bool modifierCompteParPosition(int position, Compte compte);

    bool supprimerCompte(int id);

    bool supprimerCompteParPosition(int position);

    bool reorganiserCompte(int id, int nouvellePosition);

    bool echangerPositions(int position1, int position2);

    double solde(int compteId) const;

    double totalActifs() const;

};

#endif // GESTIONCOMPTE_H
