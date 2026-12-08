#include "MainWindow.h"
#include "BaseDeDonnees.h"
#include "BudgetsWidget.h"
#include "CategoriesWidget.h"
#include "ComptesWidget.h"
#include "EcheancesWidget.h"
#include "ObjectifsWidget.h"
#include "TableauBordWidget.h"
#include "Theme.h"
#include "TransactionsWidget.h"

#include <QApplication>
#include <QButtonGroup>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , gestionCategories(&gestionTransactions)
    , gestionBudgets(&gestionTransactions)
    , gestionEcheances(&gestionTransactions)
    , gestionObjectifs(&gestionCompte)
{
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

    // L'ordre de la pile est celui de la barre latérale
    pile->addWidget(pageTableau);
    pile->addWidget(pageComptes);
    pile->addWidget(pageTransactions);
    pile->addWidget(pageEcheances);
    pile->addWidget(pageBudgets);
    pile->addWidget(pageObjectifs);
    pile->addWidget(pageCategories);

    disposition->addWidget(construireBarreLaterale());
    disposition->addWidget(pile, 1);
    setCentralWidget(centre);

    // Petite bulle en bas de la fenêtre pour confirmer une action
    bulle = new QLabel(centre);
    bulle->setObjectName("bulle");
    bulle->hide();
    minuterieBulle = new QTimer(this);
    minuterieBulle->setSingleShot(true);
    connect(minuterieBulle, &QTimer::timeout, bulle, &QLabel::hide);

    // Une modification sur un écran peut changer les chiffres des autres
    connect(pageComptes, &ComptesWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageTransactions, &TransactionsWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageEcheances, &EcheancesWidget::donneesModifiees, this, &MainWindow::rafraichirTout);
    connect(pageBudgets, &BudgetsWidget::donneesModifiees, pageTableau, &TableauBordWidget::rafraichir);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageBudgets, &BudgetsWidget::rafraichirCategories);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageTransactions, &TransactionsWidget::rafraichirListes);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageTableau, &TableauBordWidget::rafraichir);
    connect(pageCategories, &CategoriesWidget::categoriesChanged, pageEcheances, &EcheancesWidget::rafraichir);

    connect(pageComptes, &ComptesWidget::message, this, &MainWindow::afficherMessage);
    connect(pageTransactions, &TransactionsWidget::message, this, &MainWindow::afficherMessage);
    connect(pageEcheances, &EcheancesWidget::message, this, &MainWindow::afficherMessage);
    connect(pageObjectifs, &ObjectifsWidget::message, this, &MainWindow::afficherMessage);
    connect(pageTableau, &TableauBordWidget::message, this, &MainWindow::afficherMessage);
    connect(pageComptes, &ComptesWidget::ouvrirTransactions, this, [this](int compteId) {
        pageTransactions->filtrerSurCompte(compteId);
        afficherPage(2);
    });
    connect(pageTableau, &TableauBordWidget::demanderPage, this, &MainWindow::afficherPage);

    // Ctrl+1 à Ctrl+7 pour passer d'un écran à l'autre
    for (int i = 0; i < pile->count(); i++) {
        auto *raccourci = new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_1 + i), this);
        connect(raccourci, &QShortcut::activated, this, [this, i]() { afficherPage(i); });
    }

    majIcones();
    afficherPage(0);

    if (creees > 0) {
        QTimer::singleShot(600, this, [this, creees]() {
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
    colonne->addWidget(ajouterBoutonNav("Catégories", "categories", 6));
    connect(groupeNav, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &MainWindow::afficherPage);

    colonne->addStretch(1);

    boutonTheme = new QPushButton(barre);
    boutonTheme->setProperty("role", "discret");
    boutonTheme->setCursor(Qt::PointingHandCursor);
    boutonTheme->setIconSize(QSize(18, 18));
    connect(boutonTheme, &QPushButton::clicked, this, &MainWindow::basculerTheme);
    colonne->addWidget(boutonTheme);

    boutonReinitialiser = new QPushButton("Réinitialiser les données", barre);
    boutonReinitialiser->setProperty("role", "discretDanger");
    boutonReinitialiser->setCursor(Qt::PointingHandCursor);
    boutonReinitialiser->setIconSize(QSize(18, 18));
    boutonReinitialiser->setToolTip("Efface les comptes, les transactions et les budgets");
    connect(boutonReinitialiser, &QPushButton::clicked, this, &MainWindow::reinitialiser);
    colonne->addWidget(boutonReinitialiser);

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

    // Gris au repos, bleu sur l'écran affiché
    for (int i = 0; i < boutonsNav.size(); i++) {
        QIcon icone;
        icone.addPixmap(Theme::icone(iconesNav[i], c.gris).pixmap(20, 20), QIcon::Normal, QIcon::Off);
        icone.addPixmap(Theme::icone(iconesNav[i], c.bleu).pixmap(20, 20), QIcon::Normal, QIcon::On);
        boutonsNav[i]->setIcon(icone);
    }

    if (Theme::estSombre()) {
        boutonTheme->setText("  Thème clair");
        boutonTheme->setIcon(Theme::icone("soleil", c.gris));
    } else {
        boutonTheme->setText("  Thème sombre");
        boutonTheme->setIcon(Theme::icone("lune", c.gris));
    }
    boutonReinitialiser->setIcon(Theme::icone("reinitialiser", c.gris));
}

void MainWindow::afficherPage(int index)
{
    if (index < 0 || index >= pile->count())
        return;
    boutonsNav[index]->setChecked(true);
    if (pile->currentIndex() == index && pile->currentWidget()->isVisible())
        return;

    pile->setCurrentIndex(index);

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
}

void MainWindow::basculerTheme()
{
    Theme::basculer(*qApp);
    majIcones();
    // Les graphiques et les pastilles de couleur sont dessinés en code : on les refait
    rafraichirTout();
}

void MainWindow::reinitialiser()
{
    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Warning);
    boite.setWindowTitle("Réinitialiser les données");
    boite.setText("Effacer toutes les données ?");
    boite.setInformativeText("Les comptes, les transactions, les échéances, les budgets, les objectifs "
                             "et les catégories créées "
                             "seront supprimés. Les catégories par défaut seront remises. "
                             "Cette action est définitive.");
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
    rafraichirTout();
    afficherPage(0);
    afficherMessage("Les données ont été effacées");
}

void MainWindow::afficherMessage(const QString &texte)
{
    bulle->setText(texte);
    bulle->adjustSize();
    placerBulle();
    bulle->show();
    bulle->raise();
    minuterieBulle->start(2600);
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
