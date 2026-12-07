#ifndef COMPTE_H
#define COMPTE_H
#include <QString>
#include "typecompte.h"

class Compte
{
private:
    int id;
    QString nom;
    TypeCompte type;
    double soldeInitial;
    int position;

public:
    Compte();

    bool estValide() const;
    int getId() const;
    QString getNom() const;
    TypeCompte getType() const;
    double getSoldeInitial() const;
    int getPosition() const;

    void setId(int id);
    void setNom(QString nom);
    void setType(TypeCompte type);
    void setSoldeInitial(double solde);
    void setPosition(int position);
};

#endif // COMPTE_H
