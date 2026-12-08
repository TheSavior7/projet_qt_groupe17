#include "Echeance.h"

Echeance::Echeance()
{
    id = -1;
    compteId = -1;
    categorieId = -1;
    montant = 0.0;
    description = "";
    type = TypeTransaction::Depense;
    frequence = Frequence::Mensuelle;
    prochaineDate = QDate::currentDate();
    active = true;
}

bool Echeance::estValide() const
{
    return compteId > 0 && categorieId > 0 && montant > 0 && prochaineDate.isValid();
}

QDate Echeance::dateSuivante(const QDate &date) const
{
    switch (frequence) {
    case Frequence::Hebdomadaire: return date.addDays(7);
    case Frequence::Mensuelle:    return date.addMonths(1);
    case Frequence::Annuelle:     return date.addYears(1);
    }
    return date.addMonths(1);
}

int Echeance::getId() const { return id; }
int Echeance::getCompteId() const { return compteId; }
int Echeance::getCategorieId() const { return categorieId; }
double Echeance::getMontant() const { return montant; }
QString Echeance::getDescription() const { return description; }
TypeTransaction Echeance::getType() const { return type; }
Frequence Echeance::getFrequence() const { return frequence; }
QDate Echeance::getProchaineDate() const { return prochaineDate; }
bool Echeance::estActive() const { return active; }

void Echeance::setId(int nouvelId) { id = nouvelId; }
void Echeance::setCompteId(int nouveauCompte) { compteId = nouveauCompte; }
void Echeance::setCategorieId(int nouvelleCategorie) { categorieId = nouvelleCategorie; }
void Echeance::setMontant(double nouveauMontant) { montant = nouveauMontant; }
void Echeance::setDescription(const QString &texte) { description = texte; }
void Echeance::setType(TypeTransaction nouveauType) { type = nouveauType; }
void Echeance::setFrequence(Frequence nouvelleFrequence) { frequence = nouvelleFrequence; }
void Echeance::setProchaineDate(const QDate &date) { prochaineDate = date; }
void Echeance::setActive(bool estActive) { active = estActive; }
