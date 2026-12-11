// Tests unitaires de Ca$hfl00d, au format Qt Test.
// Une base neuve est créée dans un dossier temporaire et remplie par les gestionnaires ;
// chaque fonction de test contrôle un domaine. Les fonctions s'exécutent dans l'ordre où elles sont déclarées.
#include "BaseDeDonnees.h"
#include "DonneesExemple.h"
#include "EchangeCsv.h"
#include "Format.h"
#include "GestionCompte.h"
#include "GestionnaireBourse.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include "GestionnaireEcheances.h"
#include "GestionnaireObjectifs.h"
#include "GestionnaireTransaction.h"
#include "GraphiqueCours.h"
#include "HistoriqueTransactions.h"
#include "RapportMensuel.h"
#include "Simulateur.h"
#include "Theme.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class TestCashflood : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dossier;
    GestionCompte *gc = nullptr;
    GestionnaireTransaction *gt = nullptr;
    GestionnaireCategories *gcat = nullptr;
    GestionnaireBudgets *gb = nullptr;
    GestionnaireEcheances *ge = nullptr;
    GestionnaireObjectifs *go = nullptr;
    GestionnaireBourse *bourse = nullptr;
    int momo = 0, caisse = 0, livret = 0, ancien = 0;
    QDate auj = QDate::currentDate();

    int cat(const QString &nom) const
    {
        for (const Categorie &c : gcat->toutes())
            if (c.getNom() == nom)
                return c.getId();
        return -1;
    }

    int compte(const QString &nom, TypeCompte type, double solde)
    {
        Compte c;
        c.setNom(nom);
        c.setType(type);
        c.setSoldeInitial(solde);
        gc->ajouterCompte(c);
        return c.getId();
    }

    bool operation(int compteId, const QString &categorie, double montant, const QDate &date,
                   const QString &description, TypeTransaction type)
    {
        Transaction t(compteId, cat(categorie), montant, date, description, type);
        return gt->enregistrerTransaction(t);
    }

    // Contraste WCAG entre deux couleurs
    static double contraste(const QColor &a, const QColor &b)
    {
        auto lum = [](const QColor &c) {
            auto f = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
            return 0.2126 * f(c.redF()) + 0.7152 * f(c.greenF()) + 0.0722 * f(c.blueF());
        };
        const double x = lum(a), y = lum(b);
        return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(dossier.isValid());
        QVERIFY(BaseDeDonnees::instance().ouvrir(dossier.filePath("tests.db")));
        gc = new GestionCompte;
        gt = new GestionnaireTransaction;
        gcat = new GestionnaireCategories(gt);
        gb = new GestionnaireBudgets(gt);
        ge = new GestionnaireEcheances(gt);
        go = new GestionnaireObjectifs(gc);
        bourse = new GestionnaireBourse;
    }

    void baseNeuve()
    {
        QCOMPARE(cat("Alimentation") > 0, true);
        QVERIFY(cat(Virement::recu) > 0);
        QVERIFY(BaseDeDonnees::instance().estVide());
        int nonInternes = 0;
        for (const Categorie &c : gcat->toutes())
            nonInternes += c.estInterne() ? 0 : 1;
        QCOMPARE(nonInternes, 14);
    }

    void comptes()
    {
        momo = compte("MTN Mobile Money", TypeCompte::MobileMoney, 45000);
        caisse = compte("Espèces", TypeCompte::Especes, 20000);
        livret = compte("Livret épargne", TypeCompte::Epargne, 150000);
        ancien = compte("Ancien compte Moov", TypeCompte::MobileMoney, 0);
        QVERIFY(momo > 0 && caisse > 0 && livret > 0 && ancien > 0);
        QCOMPARE(gc->consulterComptes().size(), 4);
    }

    void transactions()
    {
        for (int i = 11; i >= 0; i--) {
            const QDate m(auj.addMonths(-i).year(), auj.addMonths(-i).month(), 1);
            operation(momo, "Salaire", 285000, m.addDays(1), "Salaire", TypeTransaction::Revenu);
            operation(momo, "Logement", 60000, m.addDays(3), "Loyer", TypeTransaction::Depense);
            if (i < 6)
                operation(momo, "Communication", 15000, m.addDays(5), "Abonnement internet", TypeTransaction::Depense);
            operation(caisse, "Alimentation", 38000 + (i % 3) * 7000, m.addDays(9), "Courses au marché", TypeTransaction::Depense);
            operation(caisse, "Transport", 12000 + (i % 4) * 2500, m.addDays(12), "Zémidjan", TypeTransaction::Depense);
            if (m.addDays(6) <= auj)
                gt->enregistrerVirement(momo, caisse, 60000, m.addDays(6), "Retrait au guichet",
                                        cat(Virement::emis), cat(Virement::recu));
        }
        QVERIFY(operation(ancien, "Commerce", 5000, auj.addMonths(-8), "Vente", TypeTransaction::Revenu));
        Transaction negative(momo, cat("Loisirs"), -10, auj, "Montant négatif", TypeTransaction::Depense);
        QVERIFY(!gt->enregistrerTransaction(negative));
        QVERIFY(!BaseDeDonnees::instance().estVide());
    }

    void archivage()
    {
        const double avant = gc->totalActifs();
        QVERIFY(gc->archiverCompte(ancien, true));
        QCOMPARE(gc->comptesActifs().size(), 3);
        QCOMPARE(gc->consulterComptes().size(), 4);
        QCOMPARE(gc->totalActifs(), avant);
        QVERIFY(!gc->supprimerCompte(ancien));
        QCOMPARE(gc->patrimoineAu(auj.addYears(5)), gc->totalActifs());
    }

    void categories()
    {
        QVERIFY(!gcat->supprimer(cat("Logement")));
        QVERIFY(!gcat->supprimer(cat(Virement::recu)));
        for (const Categorie &c : gcat->saisissables())
            QVERIFY(!c.estInterne());
    }

    void virements()
    {
        FiltreTransaction f;
        f.dateDebut = QDate(auj.year(), auj.month(), 1);
        f.dateFin = f.dateDebut.addMonths(1).addDays(-1);
        f.type = static_cast<int>(TypeTransaction::Depense);
        const double avecVirements = gt->somme(f);
        f.sansVirements = true;
        QCOMPARE(avecVirements - gt->somme(f), 60000.0);

        const int avant = gt->rechercher(FiltreTransaction()).size();
        gt->enregistrerVirement(caisse, momo, 1000, auj, "Essai", cat(Virement::emis), cat(Virement::recu));
        QCOMPARE(gt->rechercher(FiltreTransaction()).size(), avant + 2);
        FiltreTransaction essai;
        essai.texte = "Essai";
        const QList<Transaction> moities = gt->rechercher(essai);
        QCOMPARE(moities.size(), 2);
        QCOMPARE(moities[0].getLienId(), moities[1].getId());
        Transaction modifiee = moities[0];
        modifiee.modifierMontant(5);
        QVERIFY(!gt->modifierTransaction(modifiee));
        gt->supprimerTransaction(moities[0].getId());
        QCOMPARE(gt->rechercher(FiltreTransaction()).size(), avant);
    }

    void saisieAssistee()
    {
        QCOMPARE(gt->categorieHabituelle("loyer", TypeTransaction::Depense), cat("Logement"));
        QVERIFY(gt->descriptionsConnues().contains("Loyer"));
    }

    void historique()
    {
        HistoriqueTransactions h;
        Transaction t(momo, cat("Loisirs"), 4500, auj, "Cinéma", TypeTransaction::Depense);
        QVERIFY(gt->enregistrerTransaction(t));
        const int avant = gt->rechercher(FiltreTransaction()).size();

        // Suppression annulée puis rétablie : la transaction revient avec un autre identifiant
        const HistoriqueTransactions::Identite identite = h.identite(t.getId());
        QVERIFY(gt->supprimerTransaction(t.getId()));
        h.enregistrer({ "Suppression de Cinéma",
                        [&]() {
                            Transaction copie(momo, cat("Loisirs"), 4500, auj, "Cinéma", TypeTransaction::Depense);
                            const bool ok = gt->enregistrerTransaction(copie);
                            h.renommer(identite, gt->dernierId());
                            return ok;
                        },
                        [&]() { return gt->supprimerTransaction(*identite); } });
        QCOMPARE(gt->rechercher(FiltreTransaction()).size(), avant - 1);
        QVERIFY(h.annuler());
        QCOMPARE(gt->rechercher(FiltreTransaction()).size(), avant);
        QVERIFY(*identite != t.getId());
        QVERIFY(h.retablir());
        QCOMPARE(gt->rechercher(FiltreTransaction()).size(), avant - 1);
        QVERIFY(!h.retablir());
        QVERIFY(h.peutAnnuler());
    }

    void echeances()
    {
        QStringList reperees;
        for (const Recurrence &r : ge->detecter(auj))
            reperees << r.description;
        QVERIFY(reperees.contains("Abonnement internet"));
        QVERIFY(reperees.contains("Loyer"));
        QVERIFY(!reperees.contains("Courses au marché"));

        Echeance e;
        e.setDescription("Abonnement internet");
        e.setMontant(15000);
        e.setCompteId(momo);
        e.setCategorieId(cat("Communication"));
        e.setType(TypeTransaction::Depense);
        e.setFrequence(Frequence::Mensuelle);
        e.setProchaineDate(auj.addMonths(-2).addDays(1));
        QVERIFY(ge->creer(e));
        const int creees = ge->appliquer(auj);
        QVERIFY(creees == 2 || creees == 3);
        QVERIFY(ge->trouver(e.getId())->getProchaineDate() > auj);
        QCOMPARE(ge->appliquer(auj), 0);
    }

    void soldePrevu()
    {
        // Une dépense et un revenu prévus avant la fin du mois, un troisième après
        const QDate demain = auj.addDays(1);
        const QDate finMois(auj.year(), auj.month(), auj.daysInMonth());
        auto creer = [&](const QString &d, double montant, TypeTransaction type, const QDate &date) {
            Echeance e;
            e.setDescription(d);
            e.setMontant(montant);
            e.setCompteId(momo);
            e.setCategorieId(cat(type == TypeTransaction::Revenu ? "Autres revenus" : "Autres dépenses"));
            e.setType(type);
            e.setFrequence(Frequence::Annuelle);
            e.setProchaineDate(date);
            return ge->creer(e);
        };
        const double avant = ge->fluxPrevus(auj, finMois);
        QVERIFY(creer("Prime", 10000, TypeTransaction::Revenu, demain));
        QVERIFY(creer("Cotisation", 3000, TypeTransaction::Depense, demain));
        QVERIFY(creer("Plus tard", 99999, TypeTransaction::Depense, finMois.addDays(1)));
        if (demain <= finMois)
            QCOMPARE(ge->fluxPrevus(auj, finMois) - avant, 7000.0);
        else
            QCOMPARE(ge->fluxPrevus(auj, finMois), avant);
    }

    void budgets()
    {
        Budget b;
        b.setNom("Vie courante");
        b.setPlafond(1000);
        b.setCategorieIds({ cat("Alimentation"), cat("Transport") });
        QVERIFY(gb->creer(b));
        const QDate moisPasse = auj.addMonths(-1);
        QVERIFY(gb->consommation(b, moisPasse.month(), moisPasse.year()) > 0);
        QVERIFY(gb->plafondDepasse(b, moisPasse.month(), moisPasse.year()));
    }

    void alerteAvantDepassement()
    {
        Budget b;
        b.setNom("Sorties");
        b.setPlafond(20000);
        b.setCategorieIds({ cat("Habillement") });
        QVERIFY(gb->creer(b));
        const QDate jour(auj.year(), auj.month(), 1);
        QVERIFY(gb->alertesAvant(cat("Habillement"), 15000, jour).isEmpty());
        QVERIFY(operation(momo, "Habillement", 15000, jour, "Pagne", TypeTransaction::Depense));
        const QList<AlerteBudget> alertes = gb->alertesAvant(cat("Habillement"), 8000, jour);
        QCOMPARE(alertes.size(), 1);
        QCOMPARE(alertes[0].apres, 23000.0);
        // En modification, le montant déjà compté n'est pas pris deux fois
        QVERIFY(gb->alertesAvant(cat("Habillement"), 18000, jour, 15000).isEmpty());
    }

    void echangeCsv()
    {
        EchangeCsv csv(gt, gc, gcat);
        FiltreTransaction horsVirements;
        horsVirements.sansVirements = true;
        const QList<Transaction> exportees = gt->rechercher(horsVirements);
        QVERIFY(csv.exporter(exportees, dossier.filePath("export.csv")));
        BilanImport bilan = csv.importer(dossier.filePath("export.csv"));
        QCOMPARE(bilan.importees, 0);
        QCOMPARE(bilan.doublons, exportees.size());

        QFile fichier(dossier.filePath("import.csv"));
        QVERIFY(fichier.open(QIODevice::WriteOnly | QIODevice::Text));
        fichier.write(QString("Date;Description;Catégorie;Compte;Type;Montant\n"
                              "2026-11-15;\"Cadeau; anniversaire\";Cadeaux;Espèces;Dépense;7 500\n"
                              "15/11/2026;Inconnu;Loisirs;Wave;Dépense;1000\n"
                              "2026-11-16;Prime;Salaire;MTN Mobile Money;revenu;20000,00\n"
                              "xx;a;b;c;d;e\n").toUtf8());
        fichier.close();
        bilan = csv.importer(dossier.filePath("import.csv"));
        QCOMPARE(bilan.importees, 2);
        QCOMPARE(bilan.categoriesCreees, 1);
        QCOMPARE(bilan.rejets.size(), 2);
    }

    void objectifsEtSimulateur()
    {
        Objectif o;
        o.setNom("Épargne de précaution");
        o.setCible(900000);
        o.setEcheance(auj.addMonths(10));
        o.setCompteId(livret);
        QVERIFY(go->creer(o));
        QVERIFY(go->parMois(o, auj) > 0);
        QCOMPARE(Simulateur::projeter(100000, 0, 0, 0, 5).valeurNominale, 100000.0);
        QVERIFY(qAbs(Simulateur::projeter(100000, 0, 10, 0, 1).valeurNominale - 110000) < 1);
        QCOMPARE(Simulateur::projeter(0, 1000, 0, 0, 2).valeurNominale, 24000.0);
        const Projection fisher = Simulateur::projeter(100000, 0, 5, 5, 3);
        QVERIFY(qAbs(fisher.rendementReel) < 1e-9);
        QVERIFY(qAbs(fisher.valeurReelle - 100000) < 1);
    }

    void bourseCours()
    {
        QVERIFY(bourse->chargerCoursIntegres());
        QCOMPARE(bourse->titres().size(), 8);
        QVERIFY(bourse->chargerCoursIntegres());   // une seconde fois ne double rien
        QCOMPARE(bourse->titres().size(), 8);
        const auto apple = bourse->trouverSymbole("AAPL");
        QVERIFY(apple.has_value());
        QVERIFY(bourse->cours(apple->id).size() > 1900);
        QVERIFY(bourse->dernierJourCote().isValid());
        // Un jour sans cotation prend le dernier cours connu avant lui
        const auto dimanche = bourse->coursAu(apple->id, QDate(2025, 6, 1));
        QVERIFY(dimanche.has_value());
        QVERIFY(dimanche->date < QDate(2025, 6, 1));
    }

    void bourseDevises()
    {
        QCOMPARE(bourse->tauxEnFcfa("XOF", auj), 1.0);
        QCOMPARE(bourse->tauxEnFcfa("EUR", auj), 655.957);
        // Le dollar vaut 655,957 divisé par le cours de l'euro en dollars ce jour-là
        const auto eurusd = bourse->trouverSymbole("EURUSD");
        QVERIFY(eurusd.has_value());
        const QDate jour(2025, 3, 3);
        const double attendu = 655.957 / bourse->coursAu(eurusd->id, jour)->cloture;
        QCOMPARE(bourse->tauxEnFcfa("USD", jour), attendu);
        QVERIFY(attendu > 500 && attendu < 700);
    }

    void bourseValorisation()
    {
        const double patrimoineAvant = gc->totalActifs();
        gc->brancherPlacements([this](const QDate &d) { return bourse->valeurPortefeuille(d); });
        const auto ko = bourse->trouverSymbole("KO");
        Position p;
        p.setTitreId(ko->id);
        QVERIFY(p.setQuantite(10));
        QVERIFY(!p.setQuantite(-1));
        QVERIFY(p.setPrixAchat(60));
        QVERIFY(p.setFrais(2000));
        p.setDateAchat(QDate(2024, 3, 1));
        QVERIFY(bourse->ajouter(p));
        QCOMPARE(bourse->positions().size(), 1);

        const Valorisation v = bourse->valoriser(p);
        const double cout = 10 * 60 * bourse->tauxEnFcfa("USD", QDate(2024, 3, 1)) + 2000;
        QCOMPARE(v.coutRevient, cout);
        QCOMPARE(v.valeur, 10 * v.dernierCours * bourse->tauxEnFcfa("USD", v.dateCours));
        QCOMPARE(v.plusValue, v.valeur - v.coutRevient);
        // Le portefeuille entre dans le patrimoine, mais pas avant la date d'achat
        QVERIFY(qAbs(gc->totalActifs() - patrimoineAvant - v.valeur) < 0.01);
        QCOMPARE(bourse->valeurPortefeuille(QDate(2024, 2, 1)), 0.0);

        QVERIFY(bourse->supprimer(p.getId()));
        QVERIFY(bourse->positions().isEmpty());
    }

    void bourseImport()
    {
        QFile fichier(dossier.filePath("sonatel.csv"));
        QVERIFY(fichier.open(QIODevice::WriteOnly | QIODevice::Text));
        fichier.write("date;ouverture;haut;bas;cloture;volume\n"
                      "2026-10-01;25000;25500;24800;25300;1200\n"
                      "02/10/2026;25300;25600;25100;25450;900\n"
                      "ligne illisible\n"
                      "2026-10-03;25450;25000;25500;25200;100\n");   // haut sous le bas : rejetée
        fichier.close();
        QCOMPARE(bourse->importerCours(dossier.filePath("sonatel.csv"), "SNTS", "Sonatel", "BRVM", "XOF"), 2);
        QVERIFY(bourse->trouverSymbole("snts").has_value());
    }

    void graphiqueCours()
    {
        QList<Bougie> jours;
        for (int i = 0; i < 10; i++) {
            Bougie b;
            b.date = QDate(2026, 6, 1).addDays(i);   // le 1er juin 2026 est un lundi
            b.ouverture = 100 + i;
            b.haut = 110 + i;
            b.bas = 90 + i;
            b.cloture = 101 + i;
            b.volume = 10;
            jours << b;
        }
        const QList<Bougie> semaines = GraphiqueCours::regrouper(jours, false);
        QCOMPARE(semaines.size(), 2);
        QCOMPARE(semaines[0].ouverture, 100.0);
        QCOMPARE(semaines[0].cloture, 107.0);
        QCOMPARE(semaines[0].haut, 116.0);
        QCOMPARE(semaines[0].volume, 70.0);
        const QList<double> mm = GraphiqueCours::moyenneMobile(jours, 3);
        QCOMPARE(mm[1], 0.0);
        QCOMPARE(mm[2], (101 + 102 + 103) / 3.0);
    }

    void rapportPdf()
    {
        RapportMensuel rapport(gc, gt, gcat, gb, ge);
        const QString pdf = dossier.filePath("rapport.pdf");
        QVERIFY(rapport.exporterPdf(QDate(auj.year(), auj.month(), 1), pdf));
        QFile lecture(pdf);
        QVERIFY(lecture.open(QIODevice::ReadOnly));
        QCOMPARE(lecture.read(5), QByteArray("%PDF-"));
    }

    void formatDesMontants()
    {
        // Les milliers sont séparés par une espace insécable que la police sait afficher
        const QString insecable(QChar(0x00A0));
        QCOMPARE(Format::montant(1234567.4), "1" + insecable + "234" + insecable + "567 F CFA");
        QCOMPARE(Format::nombre(5321.456, 2), "5" + insecable + "321,46");
        QVERIFY(!Format::montant(-25000).contains(QChar(0x202F)));
    }

    void themes()
    {
        QCOMPARE(Theme::themes().size(), 7);
        QSet<QString> ids;
        for (const DefinitionTheme &t : Theme::themes()) {
            ids << t.id;
            const Couleurs &c = t.couleurs;
            QVERIFY2(contraste(c.encre, c.surface) >= 4.5, qPrintable(t.id + " : encre"));
            QVERIFY2(contraste(c.gris, c.surface) >= 4.5, qPrintable(t.id + " : gris"));
            QVERIFY2(contraste(c.surAccent, c.bleu) >= 4.5, qPrintable(t.id + " : texte sur l'accent"));
            QVERIFY2(contraste(c.surLime, c.lime) >= 4.5, qPrintable(t.id + " : carte du patrimoine"));
        }
        QCOMPARE(ids.size(), 7);
    }

    void sauvegardeEtRestauration()
    {
        BaseDeDonnees &base = BaseDeDonnees::instance();
        const int comptesAvant = gc->consulterComptes().size();
        const QString copie = dossier.filePath("sauvegarde.db");
        QVERIFY(base.sauvegarder(copie));
        QVERIFY(BaseDeDonnees::estUneBaseCashflood(copie));

        // Un fichier qui n'est pas une base de l'application est refusé
        QFile faux(dossier.filePath("faux.db"));
        QVERIFY(faux.open(QIODevice::WriteOnly));
        faux.write("pas une base");
        faux.close();
        QVERIFY(!BaseDeDonnees::estUneBaseCashflood(faux.fileName()));
        QVERIFY(!base.restaurer(faux.fileName(), dossier.filePath("securite0.db")));

        // On ajoute un compte, puis la restauration le fait disparaître
        compte("Compte en trop", TypeCompte::Autre, 1);
        QCOMPARE(gc->consulterComptes().size(), comptesAvant + 1);
        QVERIFY(base.restaurer(copie, dossier.filePath("securite.db")));
        QCOMPARE(gc->consulterComptes().size(), comptesAvant);
        QVERIFY(QFile::exists(dossier.filePath("securite.db")));
    }

    void reinitialisationEtExemple()
    {
        GestionnaireBourse bourseSeule;
        QVERIFY(!DonneesExemple::charger(*gc, *gt, *gcat, *gb, *ge, *go, bourseSeule));   // base pleine : refusé
        QVERIFY(BaseDeDonnees::instance().reinitialiser());
        QVERIFY(gc->consulterComptes().isEmpty());
        QVERIFY(gt->rechercher(FiltreTransaction()).isEmpty());
        QVERIFY(cat(Virement::recu) > 0 && cat(Virement::emis) > 0);
        QVERIFY(!bourse->titres().isEmpty());   // les cours de marché restent

        QVERIFY(DonneesExemple::charger(*gc, *gt, *gcat, *gb, *ge, *go, bourseSeule));
        QCOMPARE(gc->consulterComptes().size(), 4);
        QCOMPARE(bourseSeule.positions().size(), 3);
        QCOMPARE(gb->tous().size(), 3);
        QVERIFY(gt->rechercher(FiltreTransaction()).size() > 50);
    }

    void cleanupTestCase()
    {
        delete bourse;
        delete go;
        delete ge;
        delete gb;
        delete gcat;
        delete gt;
        delete gc;
        BaseDeDonnees::instance().fermer();
    }
};

// Le rapport PDF a besoin des polices, donc d'une application graphique ; aucune fenêtre ne s'ouvre
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("CashfloodTests");
    TestCashflood tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "tst_cashflood.moc"
