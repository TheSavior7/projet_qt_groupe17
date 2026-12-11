#pragma once
#include "Budget.h"
#include "IAgregateurTransactions.h"
#include <QDate>
#include <QString>
#include <QList>
#include <optional>

// Un budget que la dépense en cours de saisie ferait dépasser
struct AlerteBudget {
    QString nom;
    double plafond = 0;
    double avant = 0;    // consommation du mois sans la dépense
    double apres = 0;    // consommation du mois avec la dépense
};

// Cas d'usage B1 à B5.
class GestionnaireBudgets {
public:
    explicit GestionnaireBudgets(const IAgregateurTransactions *agregateur);

    bool creer(Budget &b);                    // B1 (remplit b.id)
    bool modifier(const Budget &b);           // B2
    bool supprimer(int id);                   // B3
    QList<Budget> tous() const;
    std::optional<Budget> trouver(int id) const;

    double consommation(const Budget &b, int mois, int annee) const;   // B4
    double pourcentage(const Budget &b, int mois, int annee) const;    // consommation / plafond * 100
    bool   plafondDepasse(const Budget &b, int mois, int annee) const; // B5 : même lecture, avec un seuil

    // B5 avant coup : les budgets qu'une dépense de ce montant ferait passer au-dessus du plafond.
    // dejaCompte : part de ce montant déjà enregistrée (modification d'une transaction existante).
    QList<AlerteBudget> alertesAvant(int categorieId, double montant, const QDate &date, double dejaCompte = 0) const;

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Budget &b) const;
    bool enregistrerLiens(int budgetId, const QList<int> &categorieIds);
    QList<int> chargerLiens(int budgetId) const;

    const IAgregateurTransactions *m_agregateur;
    mutable QString m_erreur;
};
