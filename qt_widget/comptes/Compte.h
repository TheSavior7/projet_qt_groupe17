#ifndef COMPTE_H
#define COMPTE_H
#include <QString>
#include "TypeCompte.h"

class Compte
{
private:
    int id;
    QString nom;
    TypeCompte type;
    double soldeInitial;
    int position;
    bool archive;     // un compte archivé garde son historique mais sort des listes de saisie

public:
    Compte();

    bool estValide() const;
    int getId() const;
    QString getNom() const;
    TypeCompte getType() const;
    double getSoldeInitial() const;
    int getPosition() const;
    bool estArchive() const;

    void setId(int id);
    void setNom(QString nom);
    void setType(TypeCompte type);
    void setSoldeInitial(double solde);
    void setPosition(int position);
    void setArchive(bool archive);
};

#endif // COMPTE_H
