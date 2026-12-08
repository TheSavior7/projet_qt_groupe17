#ifndef FILTRETRANSACTION_H
#define FILTRETRANSACTION_H
#include <QString>
#include <QDate>
#include <QList>

class QSqlQuery;

// Critères de recherche sur la table transaction_.
// Sert à la fois à afficher une liste filtrée et à calculer un total
// (solde d'un compte, consommation d'un budget, total d'une catégorie).
//
// C'est un simple paquet de paramètres : tout est public, on remplit
// seulement les critères voulus et les autres gardent leur valeur "pas de filtre".
struct FiltreTransaction
{
    int compteId = -1;           // -1 : tous les comptes
    int categorieId = -1;        // -1 : toutes les catégories
    QList<int> categorieIds;     // vide : pas de restriction (sert aux budgets)
    int type = -1;               // -1 : revenus et dépenses, sinon un TypeTransaction
    QDate dateDebut;             // date invalide : pas de borne
    QDate dateFin;
    double montantMin = -1;      // négatif : pas de borne
    double montantMax = -1;
    QString texte;               // cherché dans la description
    bool sansVirements = false;  // true : ignore les virements entre comptes (statistiques)

    // Les deux vont ensemble : clauseWhere() écrit des paramètres nommés,
    // lierValeurs() leur donne leur valeur. Jamais de valeur collée dans la requête.
    QString clauseWhere() const;
    void lierValeurs(QSqlQuery &requete) const;
};

#endif // FILTRETRANSACTION_H
