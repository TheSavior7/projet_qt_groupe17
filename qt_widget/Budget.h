#pragma once
#include <QDate>
#include <QList>
#include <QString>

// Modèle d'un budget (Lot 4, cas B1 à B5)
// Un budget vise UNE OU PLUSIEURS catégories (relation plusieurs-à-plusieurs).
struct Budget {
    int         id      = -1;
    QString     nom;
    double      plafond = 0.0;
    QDate       dateDebut;
    QDate       dateFin;
    QList<int>  categorieIds;
};
