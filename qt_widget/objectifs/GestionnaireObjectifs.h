#ifndef GESTIONNAIREOBJECTIFS_H
#define GESTIONNAIREOBJECTIFS_H
#include <QList>
#include <QString>
#include <optional>
#include "Objectif.h"

class GestionCompte;

// Objectifs d'épargne lus et écrits dans la table objectif.
class GestionnaireObjectifs
{
public:
    explicit GestionnaireObjectifs(const GestionCompte *comptes);

    bool creer(Objectif &o);
    bool modifier(const Objectif &o);
    bool supprimer(int id);
    QList<Objectif> tous() const;                 // par échéance
    std::optional<Objectif> trouver(int id) const;

    double dejaReuni(const Objectif &o) const;     // solde du compte, jamais négatif
    double pourcentage(const Objectif &o) const;   // de 0 à 100
    int moisRestants(const Objectif &o, const QDate &aujourdhui) const;   // au moins 1 tant que la date n'est pas passée
    double parMois(const Objectif &o, const QDate &aujourdhui) const;     // versement mensuel pour arriver à temps

    QString derniereErreur() const { return m_erreur; }

private:
    bool valider(const Objectif &o) const;

    const GestionCompte *m_comptes;
    mutable QString m_erreur;
};

#endif // GESTIONNAIREOBJECTIFS_H
