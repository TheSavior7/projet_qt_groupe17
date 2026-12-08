// Vérifications automatiques de Cashflood.
// Une base neuve est créée dans un dossier temporaire, remplie par les gestionnaires,
// puis chaque règle métier est contrôlée. Le programme renvoie le nombre d'échecs.
#include "BaseDeDonnees.h"
#include "GestionCompte.h"
#include "GestionnaireTransaction.h"
#include "GestionnaireCategories.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireEcheances.h"
#include "GestionnaireObjectifs.h"
#include "EchangeCsv.h"
#include "RapportMensuel.h"
#include "Simulateur.h"
#include <QApplication>
#include <QFile>
#include <QTemporaryDir>
#include <cstdio>

static int echecs = 0;
static int total = 0;

static void verifier(bool ok, const QString &quoi)
{
    total++;
    std::printf("%s %s\n", ok ? "OK   " : "ECHEC", quoi.toUtf8().constData());
    if (!ok)
        echecs++;
}

int main(int argc, char *argv[])
{
    // Le rapport PDF a besoin des polices, donc d'une application graphique, mais sans fenêtre
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    QTemporaryDir dossier;
    const QString base = dossier.filePath("verifications.db");
    verifier(BaseDeDonnees::instance().ouvrir(base), "ouverture d'une base neuve");

    GestionCompte gc;
    GestionnaireTransaction gt;
    GestionnaireCategories gcat(&gt);
    GestionnaireBudgets gb(&gt);
    GestionnaireEcheances ge(&gt);
    GestionnaireObjectifs go(&gc);

    auto cat = [&](const QString &nom) {
        for (const Categorie &c : gcat.toutes())
            if (c.getNom() == nom)
                return c.getId();
        return -1;
    };
    const QDate auj = QDate::currentDate();

    // Données : quatre comptes et douze mois d'opérations
    auto compte = [&](const QString &nom, TypeCompte t, double solde) {
        Compte c;
        c.setNom(nom);
        c.setType(t);
        c.setSoldeInitial(solde);
        gc.ajouterCompte(c);
        return c.getId();
    };
    const int momo = compte("MTN Mobile Money", TypeCompte::MobileMoney, 45000);
    const int caisse = compte("Espèces", TypeCompte::Especes, 20000);
    const int livret = compte("Livret épargne", TypeCompte::Epargne, 150000);
    const int ancien = compte("Ancien compte Moov", TypeCompte::MobileMoney, 0);
    verifier(momo > 0 && caisse > 0 && livret > 0 && ancien > 0, "création de quatre comptes");

    auto operation = [&](int compteId, const QString &categorie, double montant, QDate date,
                         const QString &description, TypeTransaction type) {
        Transaction t(compteId, cat(categorie), montant, date, description, type);
        return gt.enregistrerTransaction(t);
    };
    for (int i = 11; i >= 0; i--) {
        const QDate m(auj.addMonths(-i).year(), auj.addMonths(-i).month(), 1);
        operation(momo, "Salaire", 285000, m.addDays(1), "Salaire", TypeTransaction::Revenu);
        operation(momo, "Logement", 60000, m.addDays(3), "Loyer", TypeTransaction::Depense);
        if (i < 6)
            operation(momo, "Communication", 15000, m.addDays(5), "Abonnement internet", TypeTransaction::Depense);
        operation(caisse, "Alimentation", 38000 + (i % 3) * 7000, m.addDays(9), "Courses au marché", TypeTransaction::Depense);
        operation(caisse, "Transport", 12000 + (i % 4) * 2500, m.addDays(12), "Zémidjan", TypeTransaction::Depense);
        if (m.addDays(6) <= auj)
            gt.enregistrerVirement(momo, caisse, 60000, m.addDays(6), "Retrait au guichet",
                                   cat("Virement émis"), cat("Virement reçu"));
    }
    verifier(operation(ancien, "Commerce", 5000, auj.addMonths(-8), "Vente", TypeTransaction::Revenu),
             "enregistrement d'une transaction");
    Transaction negative(momo, cat("Loisirs"), -10, auj, "Montant négatif", TypeTransaction::Depense);
    verifier(!gt.enregistrerTransaction(negative), "un montant négatif est refusé");

    // Comptes et archivage
    const double avant = gc.totalActifs();
    verifier(gc.archiverCompte(ancien, true), "archiver un compte");
    verifier(gc.comptesActifs().size() == 3 && gc.consulterComptes().size() == 4,
             "un compte archivé sort des comptes actifs mais reste dans la liste");
    verifier(qFuzzyCompare(gc.totalActifs(), avant), "archiver ne change pas le patrimoine");
    verifier(!gc.supprimerCompte(ancien), "supprimer un compte qui porte des transactions est refusé");
    verifier(gc.patrimoineAu(auj.addYears(5)) == gc.totalActifs(), "patrimoine futur égal au total");

    // Catégories
    verifier(!gcat.supprimer(cat("Logement")), "supprimer une catégorie utilisée est refusé");
    verifier(!gcat.supprimer(cat("Virement reçu")), "une catégorie de virement est protégée");
    bool virementSaisissable = false;
    for (const Categorie &c : gcat.saisissables())
        virementSaisissable = virementSaisissable || c.estInterne();
    verifier(!virementSaisissable, "les catégories de virement ne sont pas proposées à la saisie");

    // Virements
    FiltreTransaction f;
    f.dateDebut = QDate(auj.year(), auj.month(), 1);
    f.dateFin = f.dateDebut.addMonths(1).addDays(-1);
    f.type = static_cast<int>(TypeTransaction::Depense);
    const double avecVirements = gt.somme(f);
    f.sansVirements = true;
    const double sansVirements = gt.somme(f);
    verifier(qFuzzyCompare(avecVirements - sansVirements, 60000),
             "les virements sont exclus des dépenses du mois");

    const int avantVirement = gt.rechercher(FiltreTransaction()).size();
    gt.enregistrerVirement(caisse, momo, 1000, auj, "Essai", cat("Virement émis"), cat("Virement reçu"));
    verifier(gt.rechercher(FiltreTransaction()).size() == avantVirement + 2, "un virement crée deux transactions");
    FiltreTransaction essai;
    essai.texte = "Essai";
    const QList<Transaction> moities = gt.rechercher(essai);
    verifier(moities.size() == 2 && moities[0].getLienId() == moities[1].getId(), "les deux moitiés sont liées");
    Transaction modifiee = moities[0];
    modifiee.modifierMontant(5);
    verifier(!gt.modifierTransaction(modifiee), "un virement ne se modifie pas");
    gt.supprimerTransaction(moities[0].getId());
    verifier(gt.rechercher(FiltreTransaction()).size() == avantVirement, "supprimer une moitié supprime l'autre");

    // Suggestion de catégorie
    verifier(gt.categorieHabituelle("loyer", TypeTransaction::Depense) == cat("Logement"),
             "catégorie habituelle d'une description connue");
    verifier(gt.descriptionsConnues().contains("Loyer"), "liste des descriptions connues");

    // Échéances
    QStringList reperees;
    for (const Recurrence &r : ge.detecter(auj))
        reperees << r.description;
    verifier(reperees.contains("Abonnement internet") && reperees.contains("Loyer"),
             "repérage des dépenses régulières");
    verifier(!reperees.contains("Courses au marché"), "les montants trop variables ne sont pas repérés");

    Echeance e;
    e.setDescription("Abonnement internet");
    e.setMontant(15000);
    e.setCompteId(momo);
    e.setCategorieId(cat("Communication"));
    e.setType(TypeTransaction::Depense);
    e.setFrequence(Frequence::Mensuelle);
    e.setProchaineDate(auj.addMonths(-2).addDays(1));
    verifier(ge.creer(e), "créer une échéance");
    const int creees = ge.appliquer(auj);
    verifier(creees == 2 || creees == 3, "les dates manquées sont rattrapées");
    verifier(ge.trouver(e.getId())->getProchaineDate() > auj, "la prochaine date passe après aujourd'hui");
    verifier(ge.appliquer(auj) == 0, "appliquer deux fois ne crée rien de plus");

    // Budgets
    Budget b;
    b.setNom("Vie courante");
    b.setPlafond(1000);
    b.setCategorieIds({cat("Alimentation"), cat("Transport")});
    verifier(gb.creer(b), "créer un budget");
    const int moisPasse = auj.addMonths(-1).month();
    const int anneePasse = auj.addMonths(-1).year();
    verifier(gb.consommation(b, moisPasse, anneePasse) > 0, "consommation d'un budget sur un mois");
    verifier(gb.plafondDepasse(b, moisPasse, anneePasse), "dépassement de plafond signalé");

    // Échange CSV
    EchangeCsv csv(&gt, &gc, &gcat);
    FiltreTransaction horsVirements;
    horsVirements.sansVirements = true;
    const QList<Transaction> exportees = gt.rechercher(horsVirements);
    verifier(csv.exporter(exportees, dossier.filePath("export.csv")), "export CSV");
    BilanImport bilan = csv.importer(dossier.filePath("export.csv"));
    verifier(bilan.importees == 0 && bilan.doublons == exportees.size(), "réimporter son export ne crée que des doublons");
    QFile fichier(dossier.filePath("import.csv"));
    fichier.open(QIODevice::WriteOnly | QIODevice::Text);
    fichier.write(QString("Date;Description;Catégorie;Compte;Type;Montant\n"
                          "2026-11-15;\"Cadeau; anniversaire\";Cadeaux;Espèces;Dépense;7 500\n"
                          "15/11/2026;Inconnu;Loisirs;Wave;Dépense;1000\n"
                          "2026-11-16;Prime;Salaire;MTN Mobile Money;revenu;20000,00\n"
                          "xx;a;b;c;d;e\n").toUtf8());
    fichier.close();
    bilan = csv.importer(dossier.filePath("import.csv"));
    verifier(bilan.importees == 2 && bilan.categoriesCreees == 1 && bilan.rejets.size() == 2,
             "import : lignes valides gardées, compte inconnu et ligne illisible rejetés");

    // Objectifs et simulateur
    Objectif o;
    o.setNom("Épargne de précaution");
    o.setCible(900000);
    o.setEcheance(auj.addMonths(10));
    o.setCompteId(livret);
    verifier(go.creer(o), "créer un objectif");
    verifier(go.parMois(o, auj) > 0, "versement mensuel nécessaire calculé");
    verifier(qFuzzyCompare(Simulateur::projeter(100000, 0, 0, 0, 5).valeurNominale, 100000.0),
             "sans rendement ni versement, le capital ne bouge pas");
    verifier(qAbs(Simulateur::projeter(100000, 0, 10, 0, 1).valeurNominale - 110000) < 1,
             "10 % sur un an donne 110 000");
    verifier(qFuzzyCompare(Simulateur::projeter(0, 1000, 0, 0, 2).valeurNominale, 24000.0),
             "vingt-quatre versements de 1 000 donnent 24 000");
    const Projection fisher = Simulateur::projeter(100000, 0, 5, 5, 3);
    verifier(qAbs(fisher.rendementReel) < 1e-9 && qAbs(fisher.valeurReelle - 100000) < 1,
             "rendement égal à l'inflation : rendement réel nul (Fisher)");

    // Rapport mensuel
    RapportMensuel rapport(&gc, &gt, &gcat, &gb, &ge);
    const QString pdf = dossier.filePath("rapport.pdf");
    verifier(rapport.exporterPdf(QDate(auj.year(), auj.month(), 1), pdf), "export du rapport PDF");
    QFile lecture(pdf);
    verifier(lecture.open(QIODevice::ReadOnly) && lecture.read(5) == "%PDF-", "le fichier produit est un PDF");
    lecture.close();

    // Réinitialisation
    verifier(BaseDeDonnees::instance().reinitialiser(), "réinitialiser les données");
    verifier(gc.consulterComptes().isEmpty() && gt.rechercher(FiltreTransaction()).isEmpty(),
             "après réinitialisation, plus de compte ni de transaction");
    verifier(cat("Virement reçu") > 0 && cat("Virement émis") > 0,
             "les catégories de virement sont recréées");

    BaseDeDonnees::instance().fermer();
    std::printf("\n%d vérifications, %d échec(s)\n", total, echecs);
    return echecs;
}
