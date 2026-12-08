#ifndef CATEGORIE_H
#define CATEGORIE_H
#include <QString>
#include "TypeTransaction.h"

class Categorie
{
private:
    int id;
    QString nom;
    TypeTransaction type;
    QString couleur;

public:
    Categorie();

    bool estValide() const;
    int getId() const;
    QString getNom() const;
    TypeTransaction getType() const;
    QString getCouleur() const;

    void setId(int id);
    void setNom(QString nom);
    void setType(TypeTransaction type);
    void setCouleur(QString couleur);
};

#endif // CATEGORIE_H
