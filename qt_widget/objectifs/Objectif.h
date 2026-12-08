#ifndef OBJECTIF_H
#define OBJECTIF_H
#include <QDate>
#include <QString>

// Une somme à réunir avant une date, sur un compte choisi (un livret, une caisse à part).
// L'avancement est le solde de ce compte : on suit l'argent réellement mis de côté.
class Objectif
{
private:
    int id;
    QString nom;
    double cible;
    QDate echeance;
    int compteId;

public:
    Objectif();

    bool estValide() const;

    int getId() const;
    QString getNom() const;
    double getCible() const;
    QDate getEcheance() const;
    int getCompteId() const;

    void setId(int id);
    void setNom(const QString &nom);
    void setCible(double cible);
    void setEcheance(const QDate &echeance);
    void setCompteId(int compteId);
};

#endif // OBJECTIF_H
