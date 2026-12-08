#ifndef GESTIONCOMPTE_H
#define GESTIONCOMPTE_H
#include <QList>
#include <QString>
#include <optional>
#include <QDate>
#include "Compte.h"

// Comptes lus et écrits dans la table compte.
// Utilise la connexion par défaut ouverte par BaseDeDonnees.
class GestionCompte
{
public:
    GestionCompte();

    bool ajouterCompte(Compte &compte);          // la position enregistrée est la place en fin de liste
    QList<Compte> consulterComptes() const;      // ordre d'affichage, archivés compris
    QList<Compte> comptesActifs() const;         // sans les archivés : ceux qu'on propose à la saisie
    std::optional<Compte> trouver(int id) const;
    bool modifierCompte(const Compte &compte);   // la position n'est pas modifiée ici
    bool supprimerCompte(int id);                // refusé si le compte porte des transactions
    bool deplacerCompte(int id, int sens);       // sens -1 : monter, +1 : descendre
    bool archiverCompte(int id, bool archiver);  // archiver ou ressortir des archives

    int nombreTransactions(int compteId) const;
    double solde(int compteId) const;            // solde initial plus mouvements du compte
    double totalActifs() const;                  // somme des soldes de tous les comptes
    double soldeAu(int compteId, const QDate &date) const;   // solde d'un compte à la fin de ce jour
    double patrimoineAu(const QDate &date) const; // même somme, en ne gardant que les transactions jusqu'à cette date

    QString derniereErreur() const { return m_erreur; }

private:
    mutable QString m_erreur;
};

#endif // GESTIONCOMPTE_H
