#ifndef GESTIONCOMPTE_H
#define GESTIONCOMPTE_H
#include <QList>
#include <QString>
#include <optional>
#include "compte.h"

// Comptes lus et écrits dans la table compte.
// Utilise la connexion par défaut ouverte par BaseDeDonnees.
class GestionCompte
{
public:
    GestionCompte();

    bool ajouterCompte(Compte &compte);          // la position enregistrée est la place en fin de liste
    QList<Compte> consulterComptes() const;      // ordre d'affichage
    std::optional<Compte> trouver(int id) const;
    bool modifierCompte(const Compte &compte);   // la position n'est pas modifiée ici
    bool supprimerCompte(int id);                // refusé si le compte porte des transactions
    bool deplacerCompte(int id, int sens);       // sens -1 : monter, +1 : descendre

    int nombreTransactions(int compteId) const;
    double solde(int compteId) const;            // solde initial plus mouvements du compte
    double totalActifs() const;                  // somme des soldes de tous les comptes

    QString derniereErreur() const { return m_erreur; }

private:
    mutable QString m_erreur;
};

#endif // GESTIONCOMPTE_H
