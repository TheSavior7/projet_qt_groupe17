#ifndef TITRE_H
#define TITRE_H

#include <QDate>
#include <QString>

// Une valeur cotée : action, indice, métal ou paire de devises
struct Titre
{
    int id = 0;
    QString symbole;   // AAPL, US500, XAUUSD...
    QString nom;
    QString place;     // place de cotation ou famille de marché
    QString devise;    // devise des prix : USD, EUR ou XOF
};

// Un jour de cotation : la bougie du graphique
struct Bougie
{
    QDate date;
    double ouverture = 0;
    double haut = 0;
    double bas = 0;
    double cloture = 0;
    double volume = 0;
};

#endif // TITRE_H
