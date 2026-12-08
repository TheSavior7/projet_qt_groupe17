#ifndef TRANSACTION_H
#define TRANSACTION_H
#include <QString>
#include <QDate>
#include "TypeTransaction.h"

class Transaction
{
private:
    int id;
    int compteId;
    int categorieId;
    double montant;
    QDate date;
    QString description;
    TypeTransaction type;
    int lienId;       // l'autre moitié d'un virement entre comptes, -1 sinon

public:
    Transaction();
    Transaction(int compteId, int categorieId, double montant, QDate date,
                QString description, TypeTransaction type);

    bool estValide() const;

    // Le montant est toujours stocké positif, le signe vient du type
    double montantSigne() const;

    int getId() const;
    int getCompteId() const;
    int getCategorieId() const;
    double getMontant() const;
    QDate getDate() const;
    QString getDescription() const;
    TypeTransaction getType() const;
    int getLienId() const;
    bool estVirement() const;

    void setId(int id);
    void setLienId(int lienId);
    bool modifierMontant(double montant);
    bool modifierDate(QDate date);
    bool changerCategorie(int categorieId);
    bool changerCompte(int compteId);
    void changerDescription(QString description);
    void changerType(TypeTransaction type);
};

#endif // TRANSACTION_H
