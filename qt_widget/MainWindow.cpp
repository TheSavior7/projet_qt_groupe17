#include "MainWindow.h"
#include "BaseDeDonnees.h"
#include "BourseWidget.h"
#include "BudgetsWidget.h"
#include "CategoriesWidget.h"
#include "ComptesWidget.h"
#include "DonneesExemple.h"
#include "EcheancesWidget.h"
#include "EcranOuverture.h"
#include "ObjectifsWidget.h"
#include "ParametresWidget.h"
#include "TableauBordWidget.h"
#include "Theme.h"
#include "TransactionsWidget.h"

#include <QApplication>
#include <QButtonGroup>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QFileDialog>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>

namespace {
// Place des écrans dans la pile, dans l'ordre de la barre latérale
const int PAGE_TRANSACTIONS = 2;
const int PAGE_PARAMETRES = 8;
}

MainWindow::MainWindow(QWidget *parent, double instantOuverture)
    : QMainWindow(parent)
    , gestionCategories(&gestionTransactions)
    , gestionBudgets(&gestionTransactions)
    , gestionEcheances(&gestionTransactions)
    , gestionObjectifs(&gestionCompte)
{
    // Les cours fournis entrent dans la base au premier lancement, puis le portefeuille compte dans le patrimoine
    gestionBourse.chargerCoursIntegres();
    gestionCompte.brancherPlacements([this](const QDate &date) { return gestionBourse.valeurPortefeuille(date); });

    // Les échéances arrivées à date créent leurs transactions avant le premier affichage
    const int creees = gestionEcheances.appliquer(QDate::currentDate());

    setWindowTitle("Ca$hfl00d");
    resize(1280, 820);
    setMinimumSize(1080, 700);

    auto *centre = new QWidget(this);
    auto *disposition = new QHBoxLayout(centre);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);

    pile = new QStackedWidget(centre);
    pageTableau = new TableauBordWidget(&gestionCompte, &gestionTransactions,
                                        &gestionCategories, &gestionBudgets, &gestionEcheances, pile);
    pageComptes = new ComptesWidget(&gestionCompte, &gestionTransactions, &gestionCategories, pile);
    pageTransactions = new TransactionsWidget(&gestionTransactions, &gestionCompte,
                                              &gestionCategories, pile);
    pageBudgets = new BudgetsWidget(&gestionBudgets, &gestionCategories, pile);
    pageCategories = new CategoriesWidget(&gestionCategories, pile);
    pageEcheances = new EcheancesWidget(&gestionEcheances, &gestionCompte, &gestionCategories, pile);
    pageObjectifs = new ObjectifsWidget(&gestionObjectifs, &gestionCompte, pile);
    pageTransactions->brancherHistorique(&historique);
    pageBourse = new BourseWidget(&gestionBourse, pile);
    pageParametres = new ParametresWidget(pile);

    // L'ordre de la pile est celui de la barre latérale
    pile->addWidget(pageTableau);
    pile->addWidget(pageComptes);
    pile->addWidget(pageTransactions);
    pile->addWidget(pageEcheances);
    pile->addWidget(pageBudgets);
    pile->addWidget(pageObjectifs);
    pile->addWidget(pageBourse);
    pile->addWidget(pageCategories);
    pile->addWidget(pageParametres);

    disposition->addWidget(construireBarreLaterale());
    disposition->addWidget(pile, 1);
    setCentralWidget(centre);

    // Message en bas de la fenêtre pour confirmer une action, avec Annuler quand c'est possible
    bulle = new QWidget(centre);
    bulle->setObjectName("bulle");
    bulle->setAttribute(Qt::WA_StyledBackground);
    auto *ligneBulle = new QHBoxLayout(bulle);
    ligneBulle->setContentsMargins(16, 8, 8, 8);
    ligneBulle->setSpacing(12);
    texteBulle = new QLabel(bulle);
    texteBulle->setObjectName("texteBulle");
    boutonAnnuler = new QPushButton("Annuler", bulle);
    boutonAnnuler->setObjectName("annulerBulle");
    boutonAnnuler->setCursor(Qt::PointingHandCursor);
    ligneBulle->addWidget(texteBulle);
    ligneBulle->addWidget(boutonAnnuler);
    connect(boutonAnnuler, &QPushButton::clicked, this, [this]() {
        bulle->hide();
        if (actionAnnuler) {
            auto action = actionAnnuler;
            actionAnnuler = nullptr;
            action();
            rafraichirTout();
        }
    });
    bulle->hide();
    minuterieBulle = new QTimer(this);
    minuterieBulle->setSingleShot(true);
    connect(minuterieBulle, &QTimer::timeout, this, [this]() {
        bulle->hide();
        actionAnnuler = nullptr;
    });

    // Une modification sur un écran peut changer les chiffres des autres
    connect(pageComptes, &ComptesWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageTransactions, &TransactionsWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageEcheances, &EcheancesWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageBourse, &BourseWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageBudgets, &BudgetsWidget::donneesModifiees, pageTableau, &TableauBordWidget::rafraichir);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageBudgets, &BudgetsWidget::rafraichirCategories);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageTransactions, &TransactionsWidget::rafraichirListes);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageTableau, &TableauBordWidget::rafraichir);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageEcheances, &EcheancesWidget::rafraichir);

    auto message = [this](const QString &texte) { afficherMessage(texte); };
    connect(pageComptes, &ComptesWidget::message, this, message);
    connect(pageEcheances, &EcheancesWidget::message, this, message);
    connect(pageObjectifs, &ObjectifsWidget::message, this, message);
    connect(pageTableau, &TableauBordWidget::message, this, message);
    connect(pageBourse, &BourseWidget::message, this, message);
    connect(pageTransactions, &TransactionsWidget::message, this, message);
    connect(pageTransactions, &TransactionsWidget::messageAnnulable, this,
            [this](const QString &texte, std::function<void()> annuler) { afficherMessage(texte, annuler); });
    connect(pageComptes, &ComptesWidget::ouvrirTransactions, this, [this](int compteId) {
        pageTransactions->filtrerSurCompte(compteId);
        afficherPage(PAGE_TRANSACTIONS);
    });
    connect(pageTableau, &TableauBordWidget::demanderPage, this, &MainWindow::afficherPage);
    connect(pageTableau, &TableauBordWidget::demanderExemple, this, &MainWindow::chargerExemple);

    connect(pageParametres, &ParametresWidget::themeChoisi, this, &MainWindow::appliquerTheme);
    connect(pageParametres, &ParametresWidget::demanderSauvegarde, this, &MainWindow::sauvegarder);
    connect(pageParametres, &ParametresWidget::demanderRestauration, this, &MainWindow::restaurer);
    connect(pageParametres, &ParametresWidget::demanderExemple, this, &MainWindow::chargerExemple);
    connect(pageParametres, &ParametresWidget::demanderReinitialisation, this, &MainWindow::reinitialiser);

    // Ctrl+1 à Ctrl+9 pour passer d'un écran à l'autre, Ctrl+9 étant les paramètres
    for (int i = 0; i < pile->count(); i++) {
        auto *raccourci = new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_1 + i), this);
        connect(raccourci, &QShortcut::activated, this, [this, i]() { afficherPage(i); });
    }
    // Annuler et rétablir la dernière action sur les transactions
    // (dans un champ de saisie, Ctrl+Z reste celui du champ)
    connect(new QShortcut(QKeySequence::Undo, this), &QShortcut::activated, this, &MainWindow::annuler);
    connect(new QShortcut(QKeySequence::Redo, this), &QShortcut::activated, this, &MainWindow::retablir);
    connect(new QShortcut(QKeySequence("Ctrl+Y"), this), &QShortcut::activated, this, &MainWindow::retablir);
    auto *virgule = new QShortcut(QKeySequence("Ctrl+,"), this);
    connect(virgule, &QShortcut::activated, this, [this]() { afficherPage(PAGE_PARAMETRES); });

    majIcones();
    afficherPage(0);

    // Écran d'ouverture, sauf si les animations sont coupées dans les paramètres
    if (instantOuverture >= 0 || Theme::animations())
        new EcranOuverture(centre, instantOuverture);

    if (creees > 0) {
        QTimer::singleShot(instantOuverture < 0 && Theme::animations() ? 2800 : 600, this, [this, creees]() {
            afficherMessage(QString("%1 transaction%2 ajoutée%2 par vos échéances").arg(creees).arg(creees > 1 ? "s" : ""));
        });
    }
}

QWidget *MainWindow::construireBarreLaterale()
{
    auto *barre = new QWidget(this);
    barre->setObjectName("barreLaterale");
    barre->setAttribute(Qt::WA_StyledBackground);
    barre->setFixedWidth(236);

    auto *colonne = new QVBoxLayout(barre);
    colonne->setContentsMargins(16, 24, 16, 18);
    colonne->setSpacing(4);

    auto *marque = new QLabel("Ca$hfl00d", barre);
    marque->setObjectName("marque");
    auto *marqueSous = new QLabel("Budget personnel", barre);
    marqueSous->setObjectName("marqueSous");
    colonne->addWidget(marque);
    colonne->addWidget(marqueSous);
    colonne->addSpacing(28);

    groupeNav = new QButtonGroup(this);
    groupeNav->setExclusive(true);
    colonne->addWidget(ajouterBoutonNav("Tableau de bord", "tableau", 0));
    colonne->addWidget(ajouterBoutonNav("Comptes", "comptes", 1));
    colonne->addWidget(ajouterBoutonNav("Transactions", "transactions", 2));
    colonne->addWidget(ajouterBoutonNav("Échéances", "echeances", 3));
    colonne->addWidget(ajouterBoutonNav("Budgets", "budgets", 4));
    colonne->addWidget(ajouterBoutonNav("Objectifs", "objectifs", 5));
    colonne->addWidget(ajouterBoutonNav("Bourse", "bourse", 6));
    colonne->addWidget(ajouterBoutonNav("Catégories", "categories", 7));
    connect(groupeNav, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &MainWindow::afficherPage);

    colonne->addStretch(1);

    // Les paramètres en bas, séparés des écrans de travail
    auto *separateur = new QFrame(barre);
    separateur->setProperty("role", "separateur");
    colonne->addWidget(separateur);
    colonne->addSpacing(8);
    colonne->addWidget(ajouterBoutonNav("Paramètres", "parametres", PAGE_PARAMETRES));
    boutonsNav.last()->setToolTip("Thèmes, sauvegarde et données · Ctrl+9");

    return barre;
}

QPushButton *MainWindow::ajouterBoutonNav(const QString &texte, const QString &icone, int index)
{
    auto *bouton = new QPushButton("  " + texte);
    bouton->setProperty("role", "nav");
    bouton->setCheckable(true);
    bouton->setCursor(Qt::PointingHandCursor);
    bouton->setIconSize(QSize(20, 20));
    bouton->setToolTip(QString("Ctrl+%1").arg(index + 1));
    groupeNav->addButton(bouton, index);
    boutonsNav.append(bouton);
    iconesNav.append(icone);
    return bouton;
}

void MainWindow::majIcones()
{
    const Couleurs &c = Theme::couleurs();

    // Gris au repos, couleur d'accent sur l'écran affiché
    for (int i = 0; i < boutonsNav.size(); i++) {
        QIcon icone;
        icone.addPixmap(Theme::icone(iconesNav[i], c.gris).pixmap(20, 20), QIcon::Normal, QIcon::Off);
        icone.addPixmap(Theme::icone(iconesNav[i], c.bleu).pixmap(20, 20), QIcon::Normal, QIcon::On);
        boutonsNav[i]->setIcon(icone);
    }
}

void MainWindow::afficherPage(int index)
{
    if (index < 0 || index >= pile->count())
        return;
    if (QAbstractButton *bouton = groupeNav->button(index))
        bouton->setChecked(true);
    if (pile->currentIndex() == index && pile->currentWidget()->isVisible())
        return;

    pile->setCurrentIndex(index);
    if (index == PAGE_PARAMETRES)
        pageParametres->rafraichir();
    if (!Theme::animations())
        return;

    // Fondu court : on voit que l'écran a changé, sans attendre
    QWidget *page = pile->currentWidget();
    auto *effet = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effet);
    auto *animation = new QPropertyAnimation(effet, "opacity", page);
    animation->setDuration(180);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    // L'effet est retiré à la fin, sinon il ralentit le dessin des graphiques
    connect(animation, &QPropertyAnimation::finished, page, [page]() { page->setGraphicsEffect(nullptr); });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::rafraichirTout()
{
    pageTableau->rafraichir();
    pageComptes->rafraichir();
    pageTransactions->rafraichirListes();
    pageTransactions->rafraichir();
    pageBudgets->rafraichirCategories();
    pageBudgets->rafraichir();
    pageCategories->rafraichir();
    pageEcheances->rafraichir();
    pageObjectifs->rafraichir();
    pageBourse->rafraichir();
    pageParametres->rafraichir();
}

void MainWindow::appliquerTheme(const QString &id)
{
    Theme::choisir(*qApp, id);
    majIcones();
    // Les graphiques et les pastilles de couleur sont dessinés en code : on les refait
    rafraichirTout();
    afficherMessage("Thème " + [&]() {
        for (const DefinitionTheme &t : Theme::themes()) {
            if (t.id == id)
                return t.nom;
        }
        return id;
    }() + " appliqué");
}

void MainWindow::reinitialiser()
{
    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Warning);
    boite.setWindowTitle("Réinitialiser les données");
    boite.setText("Effacer toutes les données ?");
    boite.setInformativeText("Les comptes, les transactions, les échéances, les budgets, les objectifs, "
                             "les positions de bourse et les catégories créées seront supprimés. "
                             "Les catégories par défaut seront remises. Cette action est définitive : "
                             "faites une sauvegarde avant si vous voulez pouvoir revenir en arrière.");
    QPushButton *effacer = boite.addButton("Tout effacer", QMessageBox::DestructiveRole);
    effacer->setProperty("role", "danger");
    QPushButton *annuler = boite.addButton("Annuler", QMessageBox::RejectRole);
    boite.setDefaultButton(annuler);
    boite.exec();

    if (boite.clickedButton() != effacer)
        return;

    BaseDeDonnees &base = BaseDeDonnees::instance();
    if (!base.reinitialiser()) {
        QMessageBox::critical(this, "Réinitialisation impossible", base.derniereErreur());
        return;
    }
    historique.vider();
    rafraichirTout();
    afficherPage(0);
    afficherMessage("Les données ont été effacées");
}

void MainWindow::sauvegarder()
{
    const QString propose = QDir::homePath() + "/Cashflood-sauvegarde-"
                            + QDate::currentDate().toString(Qt::ISODate) + ".db";
    const QString chemin = QFileDialog::getSaveFileName(this, "Sauvegarder les données", propose,
                                                        "Sauvegarde Ca$hfl00d (*.db)");
    if (chemin.isEmpty())
        return;
    BaseDeDonnees &base = BaseDeDonnees::instance();
    if (!base.sauvegarder(chemin)) {
        QMessageBox::warning(this, "Sauvegarde impossible", base.derniereErreur());
        return;
    }
    afficherMessage("Données sauvegardées dans " + QFileInfo(chemin).fileName());
}

void MainWindow::restaurer()
{
    const QString chemin = QFileDialog::getOpenFileName(this, "Restaurer une sauvegarde", QDir::homePath(),
                                                        "Sauvegarde Ca$hfl00d (*.db)");
    if (chemin.isEmpty())
        return;
    QString raison;
    if (!BaseDeDonnees::estUneBaseCashflood(chemin, &raison)) {
        QMessageBox::warning(this, "Restauration impossible", raison);
        return;
    }
    if (QMessageBox::question(this, "Restaurer une sauvegarde",
                              "Remplacer les données actuelles par celles de " + QFileInfo(chemin).fileName()
                                  + " ?\n\nLes données actuelles seront d'abord copiées dans le dossier "
                                    "des sauvegardes automatiques.")
        != QMessageBox::Yes)
        return;

    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/sauvegardes";
    QDir().mkpath(dossier);
    const QString copie = dossier + "/avant-restauration-"
                          + QDateTime::currentDateTime().toString("yyyy-MM-dd-HHmmss") + ".db";
    BaseDeDonnees &base = BaseDeDonnees::instance();
    if (!base.restaurer(chemin, copie)) {
        QMessageBox::critical(this, "Restauration impossible", base.derniereErreur());
        rafraichirTout();
        return;
    }
    historique.vider();
    gestionBourse.chargerCoursIntegres();   // une sauvegarde d'avant la bourse n'a pas les cours
    gestionEcheances.appliquer(QDate::currentDate());
    rafraichirTout();
    afficherPage(0);
    afficherMessage("Sauvegarde restaurée");
}

void MainWindow::chargerExemple()
{
    if (!BaseDeDonnees::instance().estVide()) {
        afficherMessage("La base contient déjà des données");
        return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool ok = DonneesExemple::charger(gestionCompte, gestionTransactions, gestionCategories,
                                            gestionBudgets, gestionEcheances, gestionObjectifs, gestionBourse);
    QApplication::restoreOverrideCursor();
    rafraichirTout();
    if (ok) {
        afficherPage(0);
        afficherMessage("Données d'exemple chargées : six mois, quatre comptes, trois placements");
    }
}

void MainWindow::annuler()
{
    QString libelle;
    if (!historique.peutAnnuler()) {
        afficherMessage("Rien à annuler");
        return;
    }
    const bool ok = historique.annuler(&libelle);
    rafraichirTout();
    afficherMessage(ok ? "Annulé : " + libelle : "Impossible d'annuler : " + libelle);
}

void MainWindow::retablir()
{
    QString libelle;
    if (!historique.peutRetablir()) {
        afficherMessage("Rien à rétablir");
        return;
    }
    const bool ok = historique.retablir(&libelle);
    rafraichirTout();
    afficherMessage(ok ? "Rétabli : " + libelle : "Impossible de rétablir : " + libelle);
}

void MainWindow::afficherMessage(const QString &texte, std::function<void()> annuler)
{
    actionAnnuler = annuler;
    texteBulle->setText(texte);
    boutonAnnuler->setVisible(static_cast<bool>(annuler));
    bulle->adjustSize();
    placerBulle();
    bulle->show();
    bulle->raise();
    minuterieBulle->start(annuler ? 6000 : 2600);   // le temps de changer d'avis
}

void MainWindow::placerBulle()
{
    // Centrée sous la zone des pages, pas sous la barre latérale
    const QRect zone = pile->geometry();
    bulle->move(zone.x() + (zone.width() - bulle->width()) / 2,
                zone.bottom() - bulle->height() - 28);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (bulle->isVisible())
        placerBulle();
}
