#pragma once
#include "Categorie.h"
#include "IAgregateurTransactions.h"
#include <QDate>
#include <QList>
#include <optional>

// Cas d'usage K1 à K5.
// Utilise la connexion QSqlDatabase par défaut (ouverte par le Lot 1).
class GestionnaireCategories {
public:
    explicit GestionnaireCategories(const IAgregateurTransactions *agregateur);

    bool creer(Categorie &c);                 // K1 (remplit c.id)
    bool modifier(const Categorie &c);        // K2
    bool supprimer(int id);                   // K3 (règle provisoire : refus si utilisée)
    QList<Categorie> toutes() const;          // K4
    std::optional<Categorie> trouver(int id) const;

    // K5 : lecture, via la méthode d'agrégation unique du Lot 2
    double totalParCategorie(int id, const QDate &debut, const QDate &fin) const;

    int nombreTransactions(int id) const;     // transactions portant cette catégorie
    int nombreBudgets(int id) const;          // budgets qui la visent

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Categorie &c) const;

    const IAgregateurTransactions *m_agregateur;
    mutable QString m_erreur;
};
