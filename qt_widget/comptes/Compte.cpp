#include "Compte.h"

Compte::Compte()
{
      id = -1;
      nom = "";
      type = TypeCompte::Autre;
      soldeInitial = 0.0;
      position = 0;
      archive = false;
}

bool Compte::estArchive() const
{
    return archive;
}

void Compte::setArchive(bool estArchive)
{
    archive = estArchive;
}

bool Compte::estValide() const
{
      return !nom.trimmed().isEmpty()
      && soldeInitial >= 0
      && position >= 0;

}
int Compte::getId() const
{
    return id;
}

QString Compte::getNom() const
{
    return nom;
}

TypeCompte Compte::getType() const
{
    return type;
}

double Compte::getSoldeInitial() const
{
    return soldeInitial;
}

int Compte::getPosition() const
{
    return position;
}

void Compte::setId(int newid)
{
    this->id = newid;
}

void Compte::setNom(QString newnom)
{
    this->nom = newnom;
}

void Compte::setType(TypeCompte newtype)
{
    this->type = newtype;
}

void Compte::setSoldeInitial(double newsolde)
{
    this->soldeInitial = newsolde;
}

void Compte::setPosition(int newposition)
{
    this->position = newposition;
}
