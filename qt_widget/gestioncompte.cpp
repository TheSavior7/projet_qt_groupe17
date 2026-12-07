#include "gestioncompte.h"
#include "GestionnaireTransaction.h"
#include "Transaction.h"
#include "TypeTransaction.h"

GestionCompte::GestionCompte()
{
    gestionnaireTransactions = nullptr;

}

void GestionCompte::definirGestionnaireTransactions(GestionnaireTransaction *gestionnaire)
{
    gestionnaireTransactions = gestionnaire;
}

bool GestionCompte::ajouterCompte(Compte compte)
{
    if (!compte.estValide())
    {
        return false;
    }

    comptes.append(compte);
    return true;
}


QList<Compte> GestionCompte::consulterComptes() const
{
    return comptes;
}


bool GestionCompte::modifierCompte(Compte compte)
{
    if (!compte.estValide() || compte.getId() <= 0)
    {
        return false;
    }

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getId() == compte.getId())
        {
            comptes[i] = compte;
            return true;
        }
    }

    return false;
}


bool GestionCompte::modifierCompteParPosition(int position, Compte compte)
{
    if (position < 0 || !compte.estValide())
        return false;

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getPosition() == position)
        {
            compte.setId(comptes[i].getId());
            compte.setPosition(position);

            comptes[i] = compte;

            return true;
        }
    }

    return false;
}



bool GestionCompte::supprimerCompte(int id)
{
    if (id <= 0)
    {
        return false;
    }

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getId() == id)
        {
            comptes.removeAt(i);
            return true;
        }
    }

    return false;
}


bool GestionCompte::supprimerCompteParPosition(int position)
{
    if (position < 0)
    {
        return false;
    }

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getPosition() == position)
        {
            comptes.removeAt(i);

            // Réorganiser les positions restantes
            for (int j = 0; j < comptes.size(); j++){
                   comptes[j].setPosition(j);
            }

            return true;
        }
    }

    return false;
}


bool GestionCompte::reorganiserCompte(int id, int nouvellePosition)
{
    if (id <= 0 || nouvellePosition < 0)
    {
        return false;
    }

    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getId() == id)
        {
            comptes[i].setPosition(nouvellePosition);
            return true;
        }
    }

    return false;
}


bool GestionCompte::echangerPositions(int position1, int position2)
{
    if (position1 < 0 || position2 < 0)
        return false;

    int index1 = -1;
    int index2 = -1;
    for (int i = 0; i < comptes.size(); i++){
        if (comptes[i].getPosition() == position1)
            index1 = i;
        if (comptes[i].getPosition() == position2)
            index2 = i;
    }
    if (index1 == -1 || index2 == -1)
        return false;

    // Échanger réellement les deux comptes dans la liste
       Compte temporaire = comptes[index1];
       comptes[index1] = comptes[index2];
       comptes[index2] = temporaire;

    // Mettre à jour leurs positions
    comptes[index1].setPosition(position2);
    comptes[index2].setPosition(position1);
    return true;
}


// Calculer le solde actuel
double GestionCompte::solde(int compteId) const
{

    // TODO : À compléter avec le gestionnaire de transactions du Lot 2.

    if (gestionnaireTransactions == nullptr)
    {
        return 0.0;
    }

    double soldeActuel = 0.0;

    // Récupérer les transactions de ce compte
    QList<Transaction> transactions = gestionnaireTransactions->consulterTransactions(compteId);

    for (int i = 0; i < transactions.size(); i++)
    {
        if (transactions[i].getType() == TypeTransaction::Revenu)
        {
            soldeActuel += transactions[i].getMontant();
        }
        else
        {
            soldeActuel -= transactions[i].getMontant();
        }
    }

    // Ajouter le solde initial du compte
    for (int i = 0; i < comptes.size(); i++)
    {
        if (comptes[i].getId() == compteId)
        {
            soldeActuel += comptes[i].getSoldeInitial();
            break;
        }
    }

    return soldeActuel;
}


double GestionCompte::totalActifs() const
{
   // TODO : À compléter avec le gestionnaire de transactions du Lot 2.

    double total = 0.0;

    for (int i = 0; i < comptes.size(); i++)
    {
        total += solde(comptes[i].getId());
    }

    return total;
}
