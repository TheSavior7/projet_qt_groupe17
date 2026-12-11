#include "Format.h"

#include <QLocale>
#include <QtMath>

namespace
{
const QLocale francais(QLocale::French, QLocale::France);
}

QString Format::nombre(double valeur, int decimales)
{
    // Qt sépare les milliers par une espace fine insécable, absente de la police Outfit :
    // elle s'affichait sans largeur. L'espace insécable ordinaire garde les chiffres groupés.
    return francais.toString(valeur, 'f', decimales).replace(QChar(0x202F), QChar(0x00A0));
}

QString Format::montant(double valeur)
{
    // Le franc CFA n'a pas de centimes
    return nombre(qRound64(valeur)) + " F CFA";
}

QString Format::montantSigne(double valeur, TypeTransaction type)
{
    if (qFuzzyIsNull(valeur))
        return montant(0);   // ni +0 ni -0
    const QString signe = (type == TypeTransaction::Revenu) ? "+" : "-";
    return signe + montant(qAbs(valeur));
}

QString Format::date(const QDate &date)
{
    return francais.toString(date, "dd MMM yyyy");
}

QString Format::mois(const QDate &date)
{
    return francais.toString(date, "MMMM yyyy");
}

QString Format::typeCompte(TypeCompte type)
{
    switch (type) {
    case TypeCompte::MobileMoney: return "Mobile Money";
    case TypeCompte::Especes:     return "Espèces";
    case TypeCompte::Epargne:     return "Épargne";
    case TypeCompte::Banque:      return "Banque";
    case TypeCompte::Autre:       return "Autre";
    }
    return "Autre";
}

QList<TypeCompte> Format::typesCompte()
{
    return { TypeCompte::MobileMoney, TypeCompte::Especes, TypeCompte::Epargne,
             TypeCompte::Banque, TypeCompte::Autre };
}
