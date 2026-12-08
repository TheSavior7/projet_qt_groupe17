#include "Categorie.h"
#include <QRegularExpression>

Categorie::Categorie()
{
    id = -1;
    nom = "";
    type = TypeTransaction::Depense;
    couleur = "#A9602F";
    interne = false;
}

bool Categorie::estInterne() const
{
    return interne;
}

void Categorie::setInterne(bool estInterne)
{
    interne = estInterne;
}

// La couleur sert directement dans les feuilles de style, un format invalide casse l'affichage.
bool Categorie::estValide() const
{
    QRegularExpression formatCouleur("^#[0-9A-Fa-f]{6}$");
    return !nom.trimmed().isEmpty()
    && formatCouleur.match(couleur).hasMatch();
}

int Categorie::getId() const
{
    return id;
}

QString Categorie::getNom() const
{
    return nom;
}

TypeTransaction Categorie::getType() const
{
    return type;
}

QString Categorie::getCouleur() const
{
    return couleur;
}

void Categorie::setId(int newid)
{
    this->id = newid;
}

void Categorie::setNom(QString newnom)
{
    this->nom = newnom;
}

void Categorie::setType(TypeTransaction newtype)
{
    this->type = newtype;
}

void Categorie::setCouleur(QString newcouleur)
{
    this->couleur = newcouleur;
}
