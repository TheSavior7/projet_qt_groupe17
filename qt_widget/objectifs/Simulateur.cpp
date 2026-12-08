#include "Simulateur.h"
#include <QtMath>

Projection Simulateur::projeter(double capital, double versementMensuel, double rendementAnnuel,
                                double inflationAnnuelle, int annees)
{
    Projection p;
    const int mois = qMax(0, annees) * 12;
    // Taux mensuel équivalent : douze mois composés redonnent le taux annuel
    const double tauxMensuel = qPow(1.0 + rendementAnnuel / 100.0, 1.0 / 12.0) - 1.0;
    const double croissance = qPow(1.0 + tauxMensuel, mois);

    p.valeurNominale = capital * croissance;
    if (qFuzzyIsNull(tauxMensuel))
        p.valeurNominale += versementMensuel * mois;
    else
        p.valeurNominale += versementMensuel * (croissance - 1.0) / tauxMensuel;

    // L'inflation ronge le pouvoir d'achat : on ramène la somme en francs d'aujourd'hui
    p.valeurReelle = p.valeurNominale / qPow(1.0 + inflationAnnuelle / 100.0, qMax(0, annees));
    p.totalVerse = capital + versementMensuel * mois;
    p.rendementReel = ((1.0 + rendementAnnuel / 100.0) / (1.0 + inflationAnnuelle / 100.0) - 1.0) * 100.0;
    return p;
}

double Simulateur::versementNecessaire(double deja, double cible, int mois)
{
    const double reste = cible - deja;
    if (reste <= 0)
        return 0;
    return reste / qMax(1, mois);
}
