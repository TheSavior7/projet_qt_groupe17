#ifndef DONNEESEXEMPLE_H
#define DONNEESEXEMPLE_H

class GestionCompte;
class GestionnaireTransaction;
class GestionnaireCategories;
class GestionnaireBudgets;
class GestionnaireEcheances;
class GestionnaireObjectifs;
class GestionnaireBourse;

// Six mois de vie d'une personne à Cotonou, pour découvrir l'application sans tout saisir :
// salaire, loyer, Mobile Money, marché, transport, budgets, échéances, un objectif et trois placements.
// Ne remplit qu'une base vide.
namespace DonneesExemple
{
    bool charger(GestionCompte &comptes, GestionnaireTransaction &transactions,
                 GestionnaireCategories &categories, GestionnaireBudgets &budgets,
                 GestionnaireEcheances &echeances, GestionnaireObjectifs &objectifs,
                 GestionnaireBourse &bourse);
}

#endif // DONNEESEXEMPLE_H
