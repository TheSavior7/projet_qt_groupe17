#include "DonneesExemple.h"
#include "BaseDeDonnees.h"
#include "GestionCompte.h"
#include "GestionnaireBourse.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include "GestionnaireEcheances.h"
#include "GestionnaireObjectifs.h"
#include "GestionnaireTransaction.h"

bool DonneesExemple::charger(GestionCompte &comptes, GestionnaireTransaction &transactions,
                             GestionnaireCategories &categories, GestionnaireBudgets &budgets,
                             GestionnaireEcheances &echeances, GestionnaireObjectifs &objectifs,
                             GestionnaireBourse &bourse)
{
    BaseDeDonnees &base = BaseDeDonnees::instance();
    if (!base.estVide())
        return false;

    auto categorie = [&](const QString &nom) {
        for (const Categorie &c : categories.toutes()) {
            if (c.getNom() == nom)
                return c.getId();
        }
        return -1;
    };
    auto compte = [&](const QString &nom, TypeCompte type, double solde) {
        Compte c;
        c.setNom(nom);
        c.setType(type);
        c.setSoldeInitial(solde);
        comptes.ajouterCompte(c);
        return c.getId();
    };

    // Pas de transaction englobante : les budgets et les virements ouvrent déjà la leur
    bourse.chargerCoursIntegres();

    const int momo = compte("MTN Mobile Money", TypeCompte::MobileMoney, 35000);
    const int caisse = compte("Espèces", TypeCompte::Especes, 15000);
    const int banque = compte("Compte courant", TypeCompte::Banque, 120000);
    const int livret = compte("Livret épargne", TypeCompte::Epargne, 200000);

    const QDate aujourdhui = QDate::currentDate();
    auto ajouter = [&](int compteId, const QString &cat, double montant, const QDate &date,
                       const QString &description, TypeTransaction type) {
        if (date > aujourdhui)
            return;
        Transaction t(compteId, categorie(cat), montant, date, description, type);
        transactions.enregistrerTransaction(t);
    };

    // Les montants varient un peu d'un mois à l'autre, comme dans la vraie vie,
    // mais restent les mêmes à chaque chargement
    const int marche[6] = { 41000, 37500, 45000, 39000, 43500, 36000 };
    const int transport[6] = { 14500, 12000, 16000, 13500, 15000, 12500 };
    const int sbee[6] = { 11500, 12800, 14200, 13100, 12400, 11900 };
    for (int i = 5; i >= 0; i--) {
        const QDate m = QDate(aujourdhui.year(), aujourdhui.month(), 1).addMonths(-i);
        const int k = 5 - i;
        ajouter(banque, "Salaire", 285000, m.addDays(0), "Salaire", TypeTransaction::Revenu);
        ajouter(banque, "Logement", 65000, m.addDays(2), "Loyer", TypeTransaction::Depense);
        ajouter(momo, "Eau et électricité", sbee[k], m.addDays(5), "Facture SBEE", TypeTransaction::Depense);
        ajouter(momo, "Communication", 10000, m.addDays(6), "Forfait internet", TypeTransaction::Depense);
        ajouter(caisse, "Alimentation", marche[k], m.addDays(8), "Courses au marché Dantokpa", TypeTransaction::Depense);
        ajouter(caisse, "Alimentation", marche[k] / 3, m.addDays(19), "Marché de Cadjèhoun", TypeTransaction::Depense);
        ajouter(caisse, "Transport", transport[k], m.addDays(10), "Zémidjan", TypeTransaction::Depense);
        if (k % 2 == 1)
            ajouter(momo, "Commerce", 30000 + k * 2500, m.addDays(15), "Vente de pagnes", TypeTransaction::Revenu);
        if (k % 2 == 0)
            ajouter(momo, "Loisirs", 15000, m.addDays(21), "Sortie entre amis", TypeTransaction::Depense);
        if (k == 2)
            ajouter(banque, "Éducation", 45000, m.addDays(12), "Frais de scolarité", TypeTransaction::Depense);
        if (k == 4)
            ajouter(momo, "Santé", 8500, m.addDays(9), "Pharmacie", TypeTransaction::Depense);
        if (m.addDays(3) <= aujourdhui)
            transactions.enregistrerVirement(banque, momo, 50000, m.addDays(3), "Rechargement Mobile Money",
                                             categorie(Virement::emis), categorie(Virement::recu));
        if (m.addDays(4) <= aujourdhui)
            transactions.enregistrerVirement(momo, caisse, 40000, m.addDays(4), "Retrait au guichet",
                                             categorie(Virement::emis), categorie(Virement::recu));
        if (m.addDays(1) <= aujourdhui)
            transactions.enregistrerVirement(banque, livret, 30000, m.addDays(1), "Épargne du mois",
                                             categorie(Virement::emis), categorie(Virement::recu));
    }

    Budget courant;
    courant.setNom("Vie courante");
    courant.setPlafond(75000);
    courant.setCategorieIds({ categorie("Alimentation"), categorie("Transport") });
    budgets.creer(courant);
    Budget sorties;
    sorties.setNom("Sorties");
    sorties.setPlafond(12000);
    sorties.setCategorieIds({ categorie("Loisirs") });
    budgets.creer(sorties);
    Budget factures;
    factures.setNom("Factures");
    factures.setPlafond(25000);
    factures.setCategorieIds({ categorie("Eau et électricité"), categorie("Communication") });
    budgets.creer(factures);

    const QDate moisProchain = QDate(aujourdhui.year(), aujourdhui.month(), 1).addMonths(1);
    auto echeance = [&](const QString &description, double montant, int compteId, const QString &cat,
                        TypeTransaction type, const QDate &date) {
        Echeance e;
        e.setDescription(description);
        e.setMontant(montant);
        e.setCompteId(compteId);
        e.setCategorieId(categorie(cat));
        e.setType(type);
        e.setFrequence(Frequence::Mensuelle);
        e.setProchaineDate(date);
        echeances.creer(e);
    };
    echeance("Salaire", 285000, banque, "Salaire", TypeTransaction::Revenu, moisProchain);
    echeance("Loyer", 65000, banque, "Logement", TypeTransaction::Depense, moisProchain.addDays(2));
    echeance("Forfait internet", 10000, momo, "Communication", TypeTransaction::Depense, moisProchain.addDays(6));
    // Une cotisation en fin de mois : le solde prévu au tableau de bord en tient compte
    const QDate cotisation = moisProchain.addDays(-3) > aujourdhui ? moisProchain.addDays(-3) : moisProchain.addDays(25);
    echeance("Cotisation de la tontine", 20000, momo, "Autres dépenses", TypeTransaction::Depense, cotisation);

    Objectif precaution;
    precaution.setNom("Épargne de précaution");
    precaution.setCible(600000);
    precaution.setEcheance(aujourdhui.addMonths(9));
    precaution.setCompteId(livret);
    objectifs.creer(precaution);

    // Trois placements achetés dans les cours fournis
    struct Achat { const char *symbole; double quantite; QDate date; double frais; };
    const QList<Achat> achats = {
        { "KO", 12, QDate(2024, 11, 4), 2500 },
        { "AAPL", 4, QDate(2025, 6, 2), 2500 },
        { "XAUUSD", 0.25, QDate(2025, 1, 6), 3000 },
    };
    for (const Achat &a : achats) {
        const auto titre = bourse.trouverSymbole(a.symbole);
        if (!titre)
            continue;
        const auto cours = bourse.coursAu(titre->id, a.date);
        if (!cours)
            continue;
        Position p;
        p.setTitreId(titre->id);
        p.setQuantite(a.quantite);
        p.setPrixAchat(cours->cloture);
        p.setFrais(a.frais);
        p.setDateAchat(a.date);
        bourse.ajouter(p);
    }

    return !comptes.consulterComptes().isEmpty();
}
