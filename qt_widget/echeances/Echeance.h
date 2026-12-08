#ifndef ECHEANCE_H
#define ECHEANCE_H
#include <QDate>
#include <QString>
#include "TypeTransaction.h"

enum class Frequence : int {
    Hebdomadaire,
    Mensuelle,
    Annuelle
};

// Une transaction qui revient : loyer, salaire, abonnement.
// À chaque date prévue, l'application crée la transaction puis avance la date.
class Echeance
{
private:
    int id;
    int compteId;
    int categorieId;
    double montant;
    QString description;
    TypeTransaction type;
    Frequence frequence;
    QDate prochaineDate;
    bool active;

public:
    Echeance();

    bool estValide() const;
    QDate dateSuivante(const QDate &date) const;   // la date d'après, selon la fréquence

    int getId() const;
    int getCompteId() const;
    int getCategorieId() const;
    double getMontant() const;
    QString getDescription() const;
    TypeTransaction getType() const;
    Frequence getFrequence() const;
    QDate getProchaineDate() const;
    bool estActive() const;

    void setId(int id);
    void setCompteId(int compteId);
    void setCategorieId(int categorieId);
    void setMontant(double montant);
    void setDescription(const QString &description);
    void setType(TypeTransaction type);
    void setFrequence(Frequence frequence);
    void setProchaineDate(const QDate &date);
    void setActive(bool active);
};

#endif // ECHEANCE_H
