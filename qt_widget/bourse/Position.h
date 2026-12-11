#ifndef POSITION_H
#define POSITION_H

#include <QDate>

// Une ligne du portefeuille : une quantité d'un titre achetée à un prix donné.
// Le prix d'achat est dans la devise du titre, les frais en F CFA.
class Position
{
public:
    Position() = default;

    int getId() const { return id; }
    int getTitreId() const { return titreId; }
    double getQuantite() const { return quantite; }
    double getPrixAchat() const { return prixAchat; }
    double getFrais() const { return frais; }
    QDate getDateAchat() const { return dateAchat; }

    void setId(int valeur) { id = valeur; }
    void setTitreId(int valeur) { titreId = valeur; }
    bool setQuantite(double valeur);
    bool setPrixAchat(double valeur);
    bool setFrais(double valeur);
    void setDateAchat(const QDate &valeur) { dateAchat = valeur; }

private:
    int id = 0;
    int titreId = 0;
    double quantite = 0;
    double prixAchat = 0;
    double frais = 0;
    QDate dateAchat;
};

#endif // POSITION_H
