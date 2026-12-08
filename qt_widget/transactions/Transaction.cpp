#include "Transaction.h"

Transaction::Transaction()
{
    id = -1;
    compteId = -1;
    categorieId = -1;
    montant = 0.0;
    date = QDate::currentDate();
    description = "";
    type = TypeTransaction::Depense;
    lienId = -1;
}

Transaction::Transaction(int compteId, int categorieId, double montant, QDate date,
                         QString description, TypeTransaction type)
{
    this->id = -1;
    this->compteId = compteId;
    this->categorieId = categorieId;
    this->montant = montant;
    this->date = date;
    this->description = description;
    this->type = type;
    this->lienId = -1;
}

int Transaction::getLienId() const
{
    return lienId;
}

bool Transaction::estVirement() const
{
    return lienId > 0;
}

void Transaction::setLienId(int lien)
{
    lienId = lien;
}

// La description est facultative
bool Transaction::estValide() const
{
    return compteId > 0
        && categorieId > 0
        && montant > 0
        && date.isValid();
}

double Transaction::montantSigne() const
{
    if (type == TypeTransaction::Revenu)
        return montant;
    return -montant;
}

int Transaction::getId() const
{
    return id;
}

int Transaction::getCompteId() const
{
    return compteId;
}

int Transaction::getCategorieId() const
{
    return categorieId;
}

double Transaction::getMontant() const
{
    return montant;
}

QDate Transaction::getDate() const
{
    return date;
}

QString Transaction::getDescription() const
{
    return description;
}

TypeTransaction Transaction::getType() const
{
    return type;
}

void Transaction::setId(int newid)
{
    this->id = newid;
}

bool Transaction::modifierMontant(double nouveauMontant)
{
    if (nouveauMontant <= 0)
        return false;
    this->montant = nouveauMontant;
    return true;
}

bool Transaction::modifierDate(QDate nouvelleDate)
{
    if (!nouvelleDate.isValid())
        return false;
    this->date = nouvelleDate;
    return true;
}

bool Transaction::changerCategorie(int nouvelleCategorie)
{
    if (nouvelleCategorie <= 0)
        return false;
    this->categorieId = nouvelleCategorie;
    return true;
}

bool Transaction::changerCompte(int nouveauCompte)
{
    if (nouveauCompte <= 0)
        return false;
    this->compteId = nouveauCompte;
    return true;
}

void Transaction::changerDescription(QString nouvelleDescription)
{
    this->description = nouvelleDescription.trimmed();
}

void Transaction::changerType(TypeTransaction nouveauType)
{
    this->type = nouveauType;
}
