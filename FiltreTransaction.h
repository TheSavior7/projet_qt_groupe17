#pragma once
#include <QDate>
#include <QList>
#include <QString>
#include <optional>

// ATTENTION : cet objet appartient au Lot 2 (Transactions).
// Ceci est une version minimale pour que le Lot 4 compile seul.
// Au moment de l'intégration, supprimer ce fichier et utiliser celui du Lot 2.
//
// Règle de la NUANCE 2 : des INTERVALLES, pas des valeurs uniques.
// POINT À CONFIRMER AVEC LE LOT 2 : categorieIds est une LISTE, car un budget
// peut viser plusieurs catégories.
struct FiltreTransaction {
    QString               texte;                  // vide = pas de filtre
    QDate                 dateDebut;              // date invalide = pas de borne
    QDate                 dateFin;
    std::optional<double> montantMin;
    std::optional<double> montantMax;
    QString               type;                   // "", "revenu" ou "depense"
    int                   compteId = -1;          // -1 = tous les comptes
    QList<int>            categorieIds;           // vide = toutes les catégories
};
