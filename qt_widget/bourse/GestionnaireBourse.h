#ifndef GESTIONNAIREBOURSE_H
#define GESTIONNAIREBOURSE_H

#include "Position.h"
#include "Titre.h"
#include <QList>
#include <QMap>
#include <QString>
#include <optional>

// Ce que vaut une position aujourd'hui, tout en F CFA
struct Valorisation
{
    double coutRevient = 0;    // achat converti au taux du jour d'achat, frais compris
    double valeur = 0;         // quantité x dernier cours, au taux du jour
    double plusValue = 0;      // valeur - coût de revient : gain latent, tant qu'on ne vend pas
    double pourcentage = 0;    // plus-value / coût de revient
    double dernierCours = 0;   // dans la devise du titre
    QDate dateCours;
};

// Titres, cours et positions, lus dans la base.
// Les cours fournis avec l'application sont chargés une fois, sans connexion à Internet.
class GestionnaireBourse
{
public:
    // Parité fixe du franc CFA : 1 euro = 655,957 F CFA depuis 1999 (BCEAO)
    static constexpr double FCFA_PAR_EURO = 655.957;

    GestionnaireBourse();

    bool chargerCoursIntegres();                       // ne fait rien si les titres existent déjà
    QList<Titre> titres() const;
    std::optional<Titre> trouverTitre(int id) const;
    std::optional<Titre> trouverSymbole(const QString &symbole) const;

    QList<Bougie> cours(int titreId, const QDate &depuis = QDate()) const;
    std::optional<Bougie> coursAu(int titreId, const QDate &date) const;   // dernier cours connu à cette date
    QDate dernierJourCote() const;

    // Combien de F CFA vaut une unité de cette devise à cette date
    double tauxEnFcfa(const QString &devise, const QDate &date) const;

    QList<Position> positions() const;
    bool ajouter(Position &position);
    bool modifier(const Position &position);
    bool supprimer(int id);

    Valorisation valoriser(const Position &position, const QDate &date = QDate::currentDate()) const;
    double valeurPortefeuille(const QDate &date) const;   // branchée sur le patrimoine

    // Import d'un fichier date;ouverture;haut;bas;cloture;volume pour un titre (créé s'il manque)
    int importerCours(const QString &chemin, const QString &symbole, const QString &nom,
                      const QString &place, const QString &devise);

    QString derniereErreur() const { return m_erreur; }

private:
    int importerTexte(int titreId, const QString &texte);
    int creerTitre(const Titre &titre);

    mutable QString m_erreur;
    mutable QMap<QString, double> m_cacheTaux;   // devise + date -> taux, les courbes le demandent souvent
};

#endif // GESTIONNAIREBOURSE_H
