#ifndef SIMULATEUR_H
#define SIMULATEUR_H

// Projection d'une épargne placée : capital de départ, versement chaque mois,
// rendement annuel, inflation. Calcul pur, sans base ni interface.
//
// Intérêts composés chaque mois, au taux mensuel équivalent au taux annuel.
// Le rendement réel suit l'équation de Fisher : (1 + nominal) / (1 + inflation) - 1.
struct Projection
{
    double valeurNominale = 0;   // ce que contiendra le compte
    double valeurReelle = 0;     // la même somme en francs d'aujourd'hui
    double totalVerse = 0;       // capital de départ plus tous les versements
    double rendementReel = 0;    // en pourcentage par an
};

namespace Simulateur
{
    Projection projeter(double capital, double versementMensuel, double rendementAnnuel,
                        double inflationAnnuelle, int annees);   // taux en pourcentage

    // Versement mensuel à faire pour passer de "deja" à "cible" en "mois" mois, sans rendement
    double versementNecessaire(double deja, double cible, int mois);
}

#endif // SIMULATEUR_H
