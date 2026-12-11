#ifndef FORMAT_H
#define FORMAT_H

#include <QDate>
#include <QList>
#include <QString>
#include "TypeCompte.h"
#include "TypeTransaction.h"

// Mise en forme des valeurs affichées, la même partout dans l'application
namespace Format
{
    QString nombre(double valeur, int decimales = 0);                 // 12 500 ou 1 234,56
    QString montant(double valeur);                                   // 12 500 F CFA
    QString montantSigne(double valeur, TypeTransaction type);        // +12 500 F CFA ou -12 500 F CFA
    QString date(const QDate &date);                                  // 08 déc. 2026
    QString mois(const QDate &date);                                  // décembre 2026
    QString typeCompte(TypeCompte type);
    QList<TypeCompte> typesCompte();
}

#endif // FORMAT_H
