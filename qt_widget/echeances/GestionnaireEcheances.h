#ifndef GESTIONNAIREECHEANCES_H
#define GESTIONNAIREECHEANCES_H
#include <QDate>
#include <QList>
#include <QString>
#include <optional>
#include "Echeance.h"

class GestionnaireTransaction;

// Dépense qui revient sans être encore une échéance : même description,
// même montant à 5 % près, au moins trois mois différents sur les six derniers.
struct Recurrence
{
    QString description;
    int compteId = -1;
    int categorieId = -1;
    double montant = 0;           // montant médian des occurrences
    int occurrences = 0;
    QDate derniereDate;
};

// Échéances lues et écrites dans la table echeance.
class GestionnaireEcheances
{
public:
    explicit GestionnaireEcheances(GestionnaireTransaction *transactions);

    bool creer(Echeance &e);
    bool modifier(const Echeance &e);
    bool supprimer(int id);                 // les transactions déjà créées restent
    QList<Echeance> toutes() const;         // par prochaine date
    std::optional<Echeance> trouver(int id) const;

    // Crée les transactions de toutes les dates passées ou du jour, puis avance chaque échéance.
    // Rend le nombre de transactions créées.
    int appliquer(const QDate &aujourdhui);

    QList<Recurrence> detecter(const QDate &aujourdhui) const;

    // Ce que les échéances actives vont ajouter (revenus) ou retirer (dépenses)
    // entre le lendemain de apres et jusqua inclus
    double fluxPrevus(const QDate &apres, const QDate &jusqua) const;

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Echeance &e) const;

    GestionnaireTransaction *m_transactions;
    mutable QString m_erreur;
};

#endif // GESTIONNAIREECHEANCES_H
