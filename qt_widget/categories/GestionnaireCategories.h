#pragma once
#include "Categorie.h"
#include "IAgregateurTransactions.h"
#include <QDate>
#include <QList>
#include <optional>

// Cas d'usage K1 à K5.
// Utilise la connexion par défaut ouverte par BaseDeDonnees.
class GestionnaireCategories {
public:
    explicit GestionnaireCategories(const IAgregateurTransactions *agregateur);

    bool creer(Categorie &c);                 // K1 (remplit c.id)
    bool modifier(const Categorie &c);        // K2
    bool supprimer(int id);                   // K3 : refus si utilisée (décision 6)
    QList<Categorie> toutes() const;          // K4, catégories des virements comprises
    QList<Categorie> saisissables() const;    // sans les catégories réservées aux virements
    int idVirement(TypeTransaction type) const;   // catégorie réservée : reçu ou émis
    std::optional<Categorie> trouver(int id) const;

    // K5 : lecture via IAgregateurTransactions::somme()
    double totalParCategorie(int id, const QDate &debut, const QDate &fin) const;

    int nombreTransactions(int id) const;     // transactions portant cette catégorie
    int nombreBudgets(int id) const;          // budgets qui la visent

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Categorie &c) const;

    const IAgregateurTransactions *m_agregateur;
    mutable QString m_erreur;
};
