#include "Objectif.h"

Objectif::Objectif()
{
    id = -1;
    nom = "";
    cible = 0.0;
    echeance = QDate::currentDate().addYears(1);
    compteId = -1;
}

bool Objectif::estValide() const
{
    return !nom.trimmed().isEmpty() && cible > 0 && echeance.isValid() && compteId > 0;
}

int Objectif::getId() const { return id; }
QString Objectif::getNom() const { return nom; }
double Objectif::getCible() const { return cible; }
QDate Objectif::getEcheance() const { return echeance; }
int Objectif::getCompteId() const { return compteId; }

void Objectif::setId(int nouvelId) { id = nouvelId; }
void Objectif::setNom(const QString &nouveauNom) { nom = nouveauNom; }
void Objectif::setCible(double nouvelleCible) { cible = nouvelleCible; }
void Objectif::setEcheance(const QDate &date) { echeance = date; }
void Objectif::setCompteId(int nouveauCompte) { compteId = nouveauCompte; }
