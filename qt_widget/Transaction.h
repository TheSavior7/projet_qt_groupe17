#ifndef TRANSACTION_H
#define TRANSACTION_H
#include <QString>
#include <QDate>
#include "TypeTransaction.h"

class Transaction{
private:
    int id;
    int compteId;
    int categorieId;
    double montant;
    TypeTransaction type;
    QString description;
    QDate date;

public:
    Transaction(){
        this->id = -1;
        this->compteId = 0;
        this->categorieId  = 0;
        this->montant = 0;
        this->description ="";
        this->type = TypeTransaction::Depense;
    }

    Transaction(int id, int compteId, int categorieId, double montant,  TypeTransaction type, QString description, QDate date){
        this->id = id;
        this->compteId = compteId;
        this->categorieId = categorieId;
        this->montant = montant;
        this->type = type;
        this->description = description;
        this->date = date;
    }
    int getId() const;

    int getCompteId() const;

    int getCategorieId() const;

    double getMontant() const;

    TypeTransaction getType() const;

    QString getDescription() const;

    QDate getDate() const;

    bool modifierMontant(double);

    bool modifierDate(QDate);

    bool changerCategorie(int);

    bool changerCompte(int);

    bool changerDescription(QString);

};

#endif // TRANSACTION_H
