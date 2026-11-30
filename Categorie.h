#pragma once
#include <QString>

// Modèle d'une catégorie (Lot 4, cas K1 à K5)
struct Categorie {
    int     id      = -1;
    QString nom;
    QString type;                 // "revenu" ou "depense"
    QString couleur = "#888888";  // format #RRGGBB
};
