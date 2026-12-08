#include "Budget.h"

Budget::Budget()
{
    id = -1;
    nom = "";
    plafond = 0.0;
}

// Un budget sans catégorie ne peut rien plafonner, il est refusé.
bool Budget::estValide() const
{
    return !nom.trimmed().isEmpty()
    && plafond > 0
    && !categorieIds.isEmpty();
}

int Budget::getId() const
{
    return id;
}

QString Budget::getNom() const
{
    return nom;
}

double Budget::getPlafond() const
{
    return plafond;
}

QList<int> Budget::getCategorieIds() const
{
    return categorieIds;
}

void Budget::setId(int newid)
{
    this->id = newid;
}

void Budget::setNom(QString newnom)
{
    this->nom = newnom;
}

void Budget::setPlafond(double newplafond)
{
    this->plafond = newplafond;
}

void Budget::setCategorieIds(QList<int> newcategorieIds)
{
    this->categorieIds = newcategorieIds;
}
