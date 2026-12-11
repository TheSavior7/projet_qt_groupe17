#include "TableauBordWidget.h"
#include "Format.h"
#include "RapportMensuel.h"
#include "Theme.h"

#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QUrl>
#include <QFrame>
#include <QGraphicsLayout>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QToolButton>
#include <QToolTip>
#include <QVBoxLayout>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>
#include <QtMath>
#include <algorithm>

using namespace QtCharts;

namespace {

QFrame *carte(const char *role = "carte")
{
    auto *cadre = new QFrame;
    cadre->setProperty("role", role);
    return cadre;
}

// Retire et détruit tout ce qu'une liste construite en code contenait
void vider(QLayout *disposition)
{
    while (QLayoutItem *element = disposition->takeAt(0)) {
        if (QWidget *w = element->widget())
            w->deleteLater();
        if (QLayout *sous = element->layout())
            vider(sous);
        delete element;
    }
}

// Graphique sans fond ni marges : la carte qui l'entoure fait le cadre
QChart *nouveauGraphique()
{
    auto *graphique = new QChart;
    graphique->setBackgroundVisible(false);
    graphique->setMargins(QMargins(0, 8, 0, 0));
    graphique->layout()->setContentsMargins(0, 0, 0, 0);
    graphique->legend()->hide();
    graphique->setAnimationOptions(Theme::animations() ? QChart::SeriesAnimations : QChart::NoAnimation);
    graphique->setAnimationDuration(450);
    return graphique;
}

// Chaque mise à jour repart d'un graphique neuf. Retirer les séries d'un graphique dont
// l'animation tourne encore faisait planter Qt Charts quand les données changeaient pendant
// l'animation (une suppression suivie d'une annulation, par exemple). L'ancien graphique,
// intact, est détruit au retour dans la boucle d'événements.
QChart *remplacerGraphique(QChartView *vue)
{
    QChart *ancien = vue->chart();
    vue->setChart(nouveauGraphique());
    if (ancien)
        ancien->deleteLater();
    return vue->chart();
}

QChartView *vueGraphique()
{
    auto *vue = new QChartView(nouveauGraphique());
    vue->setRenderHint(QPainter::Antialiasing);
    vue->setStyleSheet("background: transparent;");
    vue->setFrameShape(QFrame::NoFrame);
    return vue;
}

QString pourcent(double valeur)
{
    return QLocale(QLocale::French).toString(valeur, 'f', 0) + " %";
}

} // namespace

TableauBordWidget::TableauBordWidget(GestionCompte *comptes, GestionnaireTransaction *transactions,
                                     GestionnaireCategories *categories, GestionnaireBudgets *budgets,
                                     GestionnaireEcheances *echeances, QWidget *parent)
    : QWidget(parent)
    , m_comptes(comptes)
    , m_transactions(transactions)
    , m_categories(categories)
    , m_budgets(budgets)
    , m_echeances(echeances)
{
    const QDate aujourdhui = QDate::currentDate();
    m_mois = QDate(aujourdhui.year(), aujourdhui.month(), 1);

    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(0, 0, 0, 0);
    m_pile = new QStackedWidget(this);
    m_pile->addWidget(construireVide());
    m_pile->addWidget(construireContenu());
    page->addWidget(m_pile);

    rafraichir();
}

QWidget *TableauBordWidget::construireVide()
{
    auto *page = new QWidget;
    auto *colonne = new QVBoxLayout(page);
    colonne->setContentsMargins(36, 32, 36, 28);
    colonne->addWidget(Theme::enTete("Tableau de bord", "Votre argent, en un coup d'oeil.", nullptr, page));
    colonne->addStretch(1);

    QFrame *accueil = carte();
    accueil->setFixedWidth(520);   // largeur fixe : le texte à la ligne connaît sa hauteur
    auto *contenu = new QVBoxLayout(accueil);
    contenu->setContentsMargins(32, 30, 32, 30);
    contenu->setSpacing(10);
    contenu->addWidget(Theme::texte("Bienvenue sur Ca$hfl00d", "section", accueil));
    auto *phrase = Theme::texte("Commencez par créer un compte : votre portefeuille Mobile Money, "
                                "votre caisse d'espèces ou votre compte en banque. Le tableau de bord "
                                "se remplira avec vos premières transactions.", "sousTitre", accueil);
    phrase->setWordWrap(true);
    // Centrée, la carte reçoit sa hauteur conseillée : on réserve celle du texte une fois la police appliquée
    phrase->ensurePolished();
    phrase->setMinimumHeight(phrase->heightForWidth(520 - 64));
    contenu->addWidget(phrase);
    contenu->addSpacing(8);
    auto *bouton = new QPushButton("Créer un compte", accueil);
    bouton->setProperty("role", "primaire");
    bouton->setCursor(Qt::PointingHandCursor);
    connect(bouton, &QPushButton::clicked, this, [this]() { emit demanderPage(1); });
    // Pour découvrir l'application sans rien saisir : six mois d'exemple en un clic
    auto *exemple = new QPushButton("Essayer avec des données d'exemple", accueil);
    exemple->setCursor(Qt::PointingHandCursor);
    exemple->setToolTip("Six mois de comptes, de transactions, de budgets et trois placements");
    connect(exemple, &QPushButton::clicked, this, &TableauBordWidget::demanderExemple);
    auto *boutons = new QHBoxLayout;
    boutons->setSpacing(8);
    boutons->addWidget(bouton);
    boutons->addWidget(exemple);
    boutons->addStretch(1);
    contenu->addLayout(boutons);

    colonne->addWidget(accueil, 0, Qt::AlignHCenter);
    colonne->addStretch(2);
    return page;
}

QWidget *TableauBordWidget::construireContenu()
{
    auto *defilement = new QScrollArea;
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *page = new QWidget;
    auto *colonne = new QVBoxLayout(page);
    colonne->setContentsMargins(36, 32, 36, 32);
    colonne->setSpacing(20);

    // Choix du mois, à droite du titre
    auto *navigation = new QWidget(page);
    auto *ligneMois = new QHBoxLayout(navigation);
    ligneMois->setContentsMargins(0, 0, 0, 0);
    ligneMois->setSpacing(4);
    m_boutonPrecedent = new QToolButton(navigation);
    m_boutonSuivant = new QToolButton(navigation);
    m_boutonPrecedent->setToolTip("Mois précédent");
    m_boutonSuivant->setToolTip("Mois suivant");
    for (QToolButton *bouton : { m_boutonPrecedent, m_boutonSuivant }) {
        bouton->setIconSize(QSize(18, 18));
        bouton->setCursor(Qt::PointingHandCursor);
    }
    m_libelleMois = Theme::texte("", "section", navigation);
    m_libelleMois->setMinimumWidth(150);
    m_libelleMois->setAlignment(Qt::AlignCenter);
    ligneMois->addWidget(m_boutonPrecedent);
    ligneMois->addWidget(m_libelleMois);
    ligneMois->addWidget(m_boutonSuivant);
    connect(m_boutonPrecedent, &QToolButton::clicked, this, &TableauBordWidget::moisPrecedent);
    connect(m_boutonSuivant, &QToolButton::clicked, this, &TableauBordWidget::moisSuivant);
    ligneMois->addSpacing(12);
    auto *boutonRapport = new QPushButton("Rapport PDF", navigation);
    boutonRapport->setIcon(Theme::icone("rapport", Theme::couleurs().encre));
    boutonRapport->setIconSize(QSize(16, 16));
    boutonRapport->setObjectName("boutonRapport");
    boutonRapport->setCursor(Qt::PointingHandCursor);
    boutonRapport->setToolTip("Enregistre le rapport du mois affiché en PDF");
    connect(boutonRapport, &QPushButton::clicked, this, &TableauBordWidget::exporterRapport);
    ligneMois->addWidget(boutonRapport);
    colonne->addWidget(Theme::enTete("Tableau de bord", "Votre argent, en un coup d'oeil.", navigation, page));

    auto *grille = new QGridLayout;
    grille->setHorizontalSpacing(20);
    grille->setVerticalSpacing(20);
    for (int i = 0; i < 3; i++)
        grille->setColumnStretch(i, 1);

    // Patrimoine : la seule carte de couleur, c'est le chiffre qu'on vient chercher
    QFrame *lime = carte("carteLime");
    auto *blocLime = new QVBoxLayout(lime);
    blocLime->setContentsMargins(24, 22, 24, 22);
    blocLime->setSpacing(2);
    blocLime->addWidget(Theme::texte("Patrimoine total", "surLime", lime));
    blocLime->addStretch(1);
    m_patrimoine = Theme::texte("", "chiffreGeant", lime);
    blocLime->addWidget(m_patrimoine);
    m_nombreComptes = Theme::texte("", "surLime", lime);
    blocLime->addWidget(m_nombreComptes);
    m_soldePrevu = Theme::texte("", "surLime", lime);
    m_soldePrevu->setToolTip("Patrimoine actuel plus les échéances prévues d'ici la fin du mois");
    blocLime->addWidget(m_soldePrevu);
    lime->setMinimumHeight(176);
    grille->addWidget(lime, 0, 0);

    // Bilan du mois
    QFrame *bilan = carte();
    auto *blocBilan = new QVBoxLayout(bilan);
    blocBilan->setContentsMargins(24, 22, 24, 22);
    blocBilan->setSpacing(10);
    blocBilan->addWidget(Theme::texte("Ce mois", "etiquette", bilan));
    auto ajouterLigne = [bilan, blocBilan](const QString &libelle, QLabel *&valeur, const char *role) {
        auto *ligne = new QHBoxLayout;
        ligne->addWidget(Theme::texte(libelle, "sousTitre", bilan));
        ligne->addStretch(1);
        valeur = Theme::texte("", role, bilan);
        ligne->addWidget(valeur);
        blocBilan->addLayout(ligne);
    };
    ajouterLigne("Revenus", m_revenus, "positif");
    ajouterLigne("Dépenses", m_depenses, "etiquetteForte");
    auto *trait = new QFrame(bilan);
    trait->setProperty("role", "separateur");
    blocBilan->addWidget(trait);
    ajouterLigne("Solde net", m_net, "section");
    ajouterLigne("Taux d'épargne", m_tauxEpargne, "etiquetteForte");
    m_tauxEpargne->setToolTip("Part des revenus du mois qui n'a pas été dépensée.\n"
                              "Les virements entre comptes ne comptent pas.");
    blocBilan->addStretch(1);
    grille->addWidget(bilan, 0, 1);

    // Budgets en dépassement
    QFrame *alertes = carte();
    auto *blocAlertes = new QVBoxLayout(alertes);
    blocAlertes->setContentsMargins(24, 22, 24, 22);
    blocAlertes->setSpacing(4);
    blocAlertes->addWidget(Theme::texte("Budgets en dépassement", "etiquette", alertes));
    blocAlertes->addStretch(1);
    m_depassements = Theme::texte("", "chiffre", alertes);
    blocAlertes->addWidget(m_depassements);
    m_detailDepassements = Theme::texte("", "sousTitre", alertes);
    m_detailDepassements->setWordWrap(true);
    blocAlertes->addWidget(m_detailDepassements);
    grille->addWidget(alertes, 0, 2);

    // Six derniers mois
    QFrame *evolution = carte();
    auto *blocEvolution = new QVBoxLayout(evolution);
    blocEvolution->setContentsMargins(24, 22, 24, 18);
    blocEvolution->setSpacing(8);
    auto *enteteEvolution = new QHBoxLayout;
    enteteEvolution->addWidget(Theme::texte("Six derniers mois", "section", evolution));
    enteteEvolution->addStretch(1);
    // La pastille est une image : le rond typographique manque dans la police Outfit
    auto legende = [evolution, enteteEvolution](const QColor &couleur, const QString &texte, const QString &nom) {
        auto *pastille = new QLabel(evolution);
        pastille->setObjectName(nom);
        pastille->setPixmap(Theme::pastille(couleur).pixmap(12, 12));
        enteteEvolution->addWidget(pastille);
        enteteEvolution->addSpacing(4);
        enteteEvolution->addWidget(Theme::texte(texte, "etiquette", evolution));
    };
    legende(Theme::couleurs().vert, "Revenus", "legendeRevenus");
    enteteEvolution->addSpacing(14);
    legende(Theme::couleurs().encre, "Dépenses", "legendeDepenses");
    blocEvolution->addLayout(enteteEvolution);
    m_vueBarres = vueGraphique();
    m_vueBarres->setMinimumHeight(250);
    blocEvolution->addWidget(m_vueBarres, 1);
    grille->addWidget(evolution, 1, 0, 1, 2);

    // Dépenses par catégorie : anneau avec le total au centre
    QFrame *repartition = carte();
    auto *blocRepartition = new QVBoxLayout(repartition);
    blocRepartition->setContentsMargins(24, 22, 24, 22);
    blocRepartition->setSpacing(8);
    blocRepartition->addWidget(Theme::texte("Dépenses par catégorie", "section", repartition));
    auto *superposition = new QGridLayout;
    m_vueDonut = vueGraphique();
    m_vueDonut->setMinimumHeight(200);
    m_centreDonut = new QLabel(repartition);
    m_centreDonut->setAlignment(Qt::AlignCenter);
    m_centreDonut->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_videDonut = Theme::texte("Aucune dépense ce mois.", "vide", repartition);
    m_videDonut->setAlignment(Qt::AlignCenter);
    superposition->addWidget(m_vueDonut, 0, 0);
    superposition->addWidget(m_centreDonut, 0, 0, Qt::AlignCenter);
    superposition->addWidget(m_videDonut, 0, 0);
    blocRepartition->addLayout(superposition, 1);
    m_legendeDonut = new QVBoxLayout;
    m_legendeDonut->setSpacing(6);
    blocRepartition->addLayout(m_legendeDonut);
    grille->addWidget(repartition, 1, 2);

    // Dernières transactions
    QFrame *dernieres = carte();
    auto *blocDernieres = new QVBoxLayout(dernieres);
    blocDernieres->setContentsMargins(24, 22, 24, 14);
    blocDernieres->setSpacing(4);
    auto *enteteDernieres = new QHBoxLayout;
    enteteDernieres->addWidget(Theme::texte("Dernières transactions", "section", dernieres));
    enteteDernieres->addStretch(1);
    auto *toutVoir = new QPushButton("Tout voir", dernieres);
    toutVoir->setProperty("role", "discret");
    toutVoir->setCursor(Qt::PointingHandCursor);
    connect(toutVoir, &QPushButton::clicked, this, [this]() { emit demanderPage(2); });
    enteteDernieres->addWidget(toutVoir);
    blocDernieres->addLayout(enteteDernieres);
    m_listeDernieres = new QVBoxLayout;
    m_listeDernieres->setSpacing(0);
    blocDernieres->addLayout(m_listeDernieres);
    blocDernieres->addStretch(1);
    grille->addWidget(dernieres, 2, 0, 1, 2);

    // Budgets du mois
    QFrame *budgets = carte();
    auto *blocBudgets = new QVBoxLayout(budgets);
    blocBudgets->setContentsMargins(24, 22, 24, 22);
    blocBudgets->setSpacing(14);
    auto *enteteBudgets = new QHBoxLayout;
    enteteBudgets->addWidget(Theme::texte("Budgets du mois", "section", budgets));
    enteteBudgets->addStretch(1);
    auto *gerer = new QPushButton("Gérer", budgets);
    gerer->setProperty("role", "discret");
    gerer->setCursor(Qt::PointingHandCursor);
    connect(gerer, &QPushButton::clicked, this, [this]() { emit demanderPage(4); });
    enteteBudgets->addWidget(gerer);
    blocBudgets->addLayout(enteteBudgets);
    m_listeBudgets = new QVBoxLayout;
    m_listeBudgets->setSpacing(14);
    blocBudgets->addLayout(m_listeBudgets);
    blocBudgets->addStretch(1);
    grille->addWidget(budgets, 2, 2);

    // Patrimoine sur douze mois : la valeur des comptes à la fin de chaque mois
    QFrame *cartePatrimoine = carte();
    auto *blocPatrimoine = new QVBoxLayout(cartePatrimoine);
    blocPatrimoine->setContentsMargins(24, 22, 24, 18);
    blocPatrimoine->setSpacing(8);
    auto *entetePatrimoine = new QHBoxLayout;
    entetePatrimoine->addWidget(Theme::texte("Patrimoine sur douze mois", "section", cartePatrimoine));
    entetePatrimoine->addStretch(1);
    m_variationPatrimoine = Theme::texte("", "etiquette", cartePatrimoine);
    entetePatrimoine->addWidget(m_variationPatrimoine);
    blocPatrimoine->addLayout(entetePatrimoine);
    m_vuePatrimoine = vueGraphique();
    m_vuePatrimoine->setMinimumHeight(220);
    blocPatrimoine->addWidget(m_vuePatrimoine, 1);
    grille->addWidget(cartePatrimoine, 3, 0, 1, 2);

    // Échéances des trente prochains jours
    QFrame *carteAVenir = carte();
    auto *blocAVenir = new QVBoxLayout(carteAVenir);
    blocAVenir->setContentsMargins(24, 22, 24, 22);
    blocAVenir->setSpacing(4);
    auto *enteteAVenir = new QHBoxLayout;
    enteteAVenir->addWidget(Theme::texte("À venir", "section", carteAVenir));
    enteteAVenir->addStretch(1);
    auto *voirEcheances = new QPushButton("Échéances", carteAVenir);
    voirEcheances->setProperty("role", "discret");
    voirEcheances->setCursor(Qt::PointingHandCursor);
    connect(voirEcheances, &QPushButton::clicked, this, [this]() { emit demanderPage(3); });
    enteteAVenir->addWidget(voirEcheances);
    blocAVenir->addLayout(enteteAVenir);
    m_listeAVenir = new QVBoxLayout;
    m_listeAVenir->setSpacing(0);
    blocAVenir->addLayout(m_listeAVenir);
    blocAVenir->addStretch(1);
    grille->addWidget(carteAVenir, 3, 2);

    colonne->addLayout(grille);
    colonne->addStretch(1);
    defilement->setWidget(page);
    return defilement;
}

void TableauBordWidget::rafraichir()
{
    const bool aucunCompte = m_comptes->consulterComptes().isEmpty();
    m_pile->setCurrentIndex(aucunCompte ? 0 : 1);
    if (aucunCompte)
        return;

    const Couleurs &c = Theme::couleurs();
    m_boutonPrecedent->setIcon(Theme::icone("gauche", c.encre));
    m_boutonSuivant->setIcon(Theme::icone("droite", c.encre));
    // Pas de navigation vers un mois qui n'a pas encore commencé
    const QDate aujourdhui = QDate::currentDate();
    m_boutonSuivant->setEnabled(m_mois < QDate(aujourdhui.year(), aujourdhui.month(), 1));
    QString mois = Format::mois(m_mois);
    mois[0] = mois[0].toUpper();
    m_libelleMois->setText(mois);

    // La pastille de légende du graphique suit le thème
    auto *legendeRevenus = findChild<QLabel *>("legendeRevenus");
    auto *legendeDepenses = findChild<QLabel *>("legendeDepenses");
    legendeRevenus->setPixmap(Theme::pastille(c.vert).pixmap(12, 12));
    legendeDepenses->setPixmap(Theme::pastille(c.encre).pixmap(12, 12));

    majChiffres();
    majDonut();
    majBarres();
    majBudgets();
    majDernieres();
    majPatrimoine();
    majAVenir();
}

void TableauBordWidget::moisPrecedent()
{
    m_mois = m_mois.addMonths(-1);
    rafraichir();
}

void TableauBordWidget::moisSuivant()
{
    m_mois = m_mois.addMonths(1);
    rafraichir();
}

double TableauBordWidget::totalMois(const QDate &premierJour, TypeTransaction type, int categorieId) const
{
    FiltreTransaction filtre;
    filtre.type = static_cast<int>(type);
    filtre.dateDebut = premierJour;
    filtre.dateFin = premierJour.addMonths(1).addDays(-1);
    filtre.categorieId = categorieId;
    filtre.sansVirements = true;   // un virement n'est ni gagné ni dépensé
    return m_transactions->somme(filtre);
}

void TableauBordWidget::majChiffres()
{
    const int nombre = m_comptes->consulterComptes().size();
    m_patrimoine->setText(Format::montant(m_comptes->totalActifs()));
    m_nombreComptes->setText(nombre == 1 ? "Sur 1 compte" : QString("Sur %1 comptes").arg(nombre));

    // Prévision : ce que les échéances vont encore ajouter ou retirer d'ici la fin du mois en cours
    const QDate aujourdhui = QDate::currentDate();
    const QDate finMois(aujourdhui.year(), aujourdhui.month(), aujourdhui.daysInMonth());
    const double flux = m_echeances->fluxPrevus(aujourdhui, finMois);
    m_soldePrevu->setText(flux == 0.0 ? QString("Aucune échéance d'ici le %1").arg(Format::date(finMois))
                                      : QString("Prévu au %1 : %2").arg(Format::date(finMois),
                                                                        Format::montant(m_comptes->totalActifs() + flux)));

    const double revenus = totalMois(m_mois, TypeTransaction::Revenu);
    const double depenses = totalMois(m_mois, TypeTransaction::Depense);
    const double net = revenus - depenses;
    m_revenus->setText(Format::montantSigne(revenus, TypeTransaction::Revenu));
    m_depenses->setText(Format::montantSigne(depenses, TypeTransaction::Depense));
    m_net->setText(Format::montantSigne(net, net >= 0 ? TypeTransaction::Revenu : TypeTransaction::Depense));
    Theme::changerRole(m_net, net < 0 ? "alerte" : "section");
    if (revenus > 0)
        m_tauxEpargne->setText(QLocale(QLocale::French).toString(net / revenus * 100, 'f', 0) + " %");
    else
        m_tauxEpargne->setText("Sans revenu");
    Theme::changerRole(m_tauxEpargne, revenus > 0 && net < 0 ? "alerte" : "etiquetteForte");

    QStringList depasses;
    const QList<Budget> budgets = m_budgets->tous();
    for (const Budget &b : budgets) {
        if (m_budgets->plafondDepasse(b, m_mois.month(), m_mois.year()))
            depasses << b.getNom();
    }
    m_depassements->setText(QString::number(depasses.size()));
    Theme::changerRole(m_depassements, depasses.isEmpty() ? "chiffre" : "chiffreAlerte");
    if (budgets.isEmpty())
        m_detailDepassements->setText("Aucun budget défini.");
    else if (depasses.isEmpty())
        m_detailDepassements->setText(QString("Les %1 budgets tiennent leur plafond.").arg(budgets.size()));
    else
        m_detailDepassements->setText(depasses.join(", "));
}

void TableauBordWidget::majDonut()
{
    const Couleurs &c = Theme::couleurs();

    struct Part { QString nom; QColor couleur; double montant; };
    QList<Part> parts;
    double total = 0;
    for (const Categorie &categorie : m_categories->saisissables()) {
        if (categorie.getType() != TypeTransaction::Depense)
            continue;
        const double montant = totalMois(m_mois, TypeTransaction::Depense, categorie.getId());
        if (montant <= 0)
            continue;
        parts.append({ categorie.getNom(), QColor(categorie.getCouleur()), montant });
        total += montant;
    }
    std::sort(parts.begin(), parts.end(), [](const Part &a, const Part &b) { return a.montant > b.montant; });

    QChart *graphique = remplacerGraphique(m_vueDonut);
    vider(m_legendeDonut);

    const bool vide = parts.isEmpty();
    m_vueDonut->setVisible(!vide);
    m_centreDonut->setVisible(!vide);
    m_videDonut->setVisible(vide);
    if (vide)
        return;

    auto *serie = new QPieSeries;
    serie->setHoleSize(0.64);
    serie->setPieSize(0.94);
    for (const Part &part : parts) {
        QPieSlice *tranche = serie->append(part.nom, part.montant);
        tranche->setColor(part.couleur);
        tranche->setBorderColor(c.surface);
        tranche->setBorderWidth(2);
        tranche->setExplodeDistanceFactor(0.05);
    }
    graphique->addSeries(serie);

    // Au centre : le total, ou la catégorie survolée
    m_texteCentre = QString("<div style='color:%1; font-size:12px'>Total</div>"
                            "<div style='font-family:\"Outfit SemiBold\"; font-size:18px; color:%2'>%3</div>")
                        .arg(c.gris.name(), c.encre.name(), Format::montant(total));
    m_centreDonut->setText(m_texteCentre);
    connect(serie, &QPieSeries::hovered, this, [this, total, c](QPieSlice *tranche, bool dessus) {
        tranche->setExploded(dessus);
        if (!dessus) {
            m_centreDonut->setText(m_texteCentre);
            return;
        }
        m_centreDonut->setText(QString("<div style='color:%1; font-size:12px'>%2 &middot; %3</div>"
                                       "<div style='font-family:\"Outfit SemiBold\"; font-size:18px; color:%4'>%5</div>")
                                   .arg(c.gris.name(), tranche->label().toHtmlEscaped(),
                                        pourcent(tranche->value() / total * 100), c.encre.name(),
                                        Format::montant(tranche->value())));
    });

    // Légende : les quatre plus grosses catégories
    for (int i = 0; i < parts.size() && i < 4; i++) {
        auto *ligne = new QHBoxLayout;
        ligne->setSpacing(8);
        auto *point = new QLabel;
        point->setPixmap(Theme::pastille(parts[i].couleur).pixmap(12, 12));
        ligne->addWidget(point);
        ligne->addWidget(Theme::texte(parts[i].nom, "sousTitre"), 1);
        ligne->addWidget(Theme::texte(pourcent(parts[i].montant / total * 100), "etiquette"));
        m_legendeDonut->addLayout(ligne);
    }
}

void TableauBordWidget::majBarres()
{
    const Couleurs &c = Theme::couleurs();
    QChart *graphique = remplacerGraphique(m_vueBarres);

    auto *revenus = new QBarSet("Revenus");
    auto *depenses = new QBarSet("Dépenses");
    revenus->setColor(c.vert);
    depenses->setColor(c.encre);
    revenus->setBorderColor(Qt::transparent);
    depenses->setBorderColor(Qt::transparent);

    QStringList mois;
    QList<QDate> debuts;
    double maximum = 0;
    const QLocale francais(QLocale::French);
    for (int i = 5; i >= 0; i--) {
        const QDate debut = m_mois.addMonths(-i);
        debuts << debut;
        QString nom = francais.toString(debut, "MMM");
        nom[0] = nom[0].toUpper();
        mois << nom;
        const double r = totalMois(debut, TypeTransaction::Revenu);
        const double d = totalMois(debut, TypeTransaction::Depense);
        *revenus << r;
        *depenses << d;
        maximum = qMax(maximum, qMax(r, d));
    }

    auto *serie = new QBarSeries;
    serie->append(revenus);
    serie->append(depenses);
    serie->setBarWidth(0.62);
    graphique->addSeries(serie);

    QFont police("Outfit");
    police.setPixelSize(12);

    auto *axeMois = new QBarCategoryAxis;
    axeMois->append(mois);
    axeMois->setLabelsFont(police);
    axeMois->setLabelsColor(c.gris);
    axeMois->setGridLineVisible(false);
    axeMois->setLinePen(QPen(c.bordure));
    graphique->addAxis(axeMois, Qt::AlignBottom);
    serie->attachAxis(axeMois);

    // Axe gradué à la main pour écrire les montants avec l'espace des milliers
    // (QValueAxis n'accepte qu'un format printf)
    // Pas de graduation pris dans la suite 1, 2, 5, 10, 20, 50... (en milliers)
    const double pasPossibles[] = { 1000, 2000, 5000 };
    double pas = 1000;
    for (double facteur = 1; pas * 4 < maximum; facteur *= 10) {
        for (double base : pasPossibles) {
            pas = base * facteur;
            if (pas * 4 >= maximum)
                break;
        }
    }
    auto *axeMontants = new QCategoryAxis;
    axeMontants->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    axeMontants->setRange(0, pas * 4);
    axeMontants->setStartValue(0);
    for (int i = 0; i <= 4; i++)
        axeMontants->append(Format::nombre(pas * i), pas * i);
    axeMontants->setLabelsFont(police);
    axeMontants->setLabelsColor(c.gris);
    axeMontants->setGridLinePen(QPen(c.bordure, 1, Qt::DashLine));
    axeMontants->setLineVisible(false);
    graphique->addAxis(axeMontants, Qt::AlignLeft);
    serie->attachAxis(axeMontants);

    // Le survol donne le montant exact, que l'axe ne montre qu'à peu près
    connect(serie, &QBarSeries::hovered, this, [debuts](bool dessus, int index, QBarSet *barre) {
        if (!dessus) {
            QToolTip::hideText();
            return;
        }
        const TypeTransaction type = barre->label() == "Revenus" ? TypeTransaction::Revenu
                                                                   : TypeTransaction::Depense;
        QString mois = Format::mois(debuts.value(index));
        mois[0] = mois[0].toUpper();
        QToolTip::showText(QCursor::pos(), QString("%1\n%2 : %3")
                                               .arg(mois, barre->label(),
                                                    Format::montantSigne(barre->at(index), type)));
    });
}

void TableauBordWidget::majBudgets()
{
    vider(m_listeBudgets);
    const QList<Budget> budgets = m_budgets->tous();
    if (budgets.isEmpty()) {
        auto *vide = Theme::texte("Aucun budget. Fixez un plafond pour une ou plusieurs catégories "
                                  "dans l'écran Budgets.", "sousTitre");
        vide->setWordWrap(true);
        m_listeBudgets->addWidget(vide);
        return;
    }

    for (const Budget &b : budgets) {
        const double consomme = m_budgets->consommation(b, m_mois.month(), m_mois.year());
        const double taux = m_budgets->pourcentage(b, m_mois.month(), m_mois.year());

        // Nom et pourcentage, la barre, puis le détail en petit
        auto *bloc = new QVBoxLayout;
        bloc->setSpacing(6);
        auto *ligne = new QHBoxLayout;
        ligne->addWidget(Theme::texte(b.getNom(), "etiquetteForte"), 1);
        ligne->addWidget(Theme::texte(pourcent(taux), taux > 100 ? "alerte" : "etiquette"));
        bloc->addLayout(ligne);

        auto *barre = new QProgressBar;
        barre->setRange(0, 100);
        barre->setValue(qMin(100, qRound(taux)));
        barre->setTextVisible(false);
        barre->setProperty("etat", taux > 100 ? "depasse" : (taux >= 80 ? "proche" : "normal"));
        bloc->addWidget(barre);
        bloc->addWidget(Theme::texte(QString("%1 dépensés sur %2").arg(Format::montant(consomme),
                                                                       Format::montant(b.getPlafond())),
                                     "etiquette"));
        m_listeBudgets->addLayout(bloc);
    }
}

void TableauBordWidget::majDernieres()
{
    vider(m_listeDernieres);

    FiltreTransaction tout;
    QList<Transaction> liste = m_transactions->rechercher(tout);
    if (liste.isEmpty()) {
        m_listeDernieres->addWidget(Theme::texte("Aucune transaction pour le moment.", "sousTitre"));
        return;
    }

    QHash<int, Categorie> categories;
    for (const Categorie &categorie : m_categories->toutes())
        categories.insert(categorie.getId(), categorie);

    for (int i = 0; i < liste.size() && i < 6; i++) {
        const Transaction &t = liste[i];
        const Categorie categorie = categories.value(t.getCategorieId());

        auto *ligne = new QWidget;
        ligne->setMinimumHeight(52);
        auto *disposition = new QHBoxLayout(ligne);
        disposition->setContentsMargins(0, 6, 0, 6);
        disposition->setSpacing(12);

        // Pastille de la catégorie, en grand, à la place d'une icône
        auto *point = new QLabel;
        QPixmap image = Theme::pastille(QColor(categorie.getCouleur())).pixmap(24, 24);
        point->setPixmap(image);
        point->setFixedSize(24, 24);
        disposition->addWidget(point);

        auto *textes = new QVBoxLayout;
        textes->setSpacing(0);
        const QString titre = t.getDescription().isEmpty() ? categorie.getNom() : t.getDescription();
        QLabel *libelle = Theme::texte(titre, "etiquetteForte");
        textes->addWidget(libelle);
        textes->addWidget(Theme::texte(categorie.getNom() + ", " + Format::date(t.getDate()), "etiquette"));
        disposition->addLayout(textes, 1);

        QLabel *montant = Theme::texte(Format::montantSigne(t.getMontant(), t.getType()),
                                       t.getType() == TypeTransaction::Revenu ? "positif" : "etiquetteForte");
        disposition->addWidget(montant);
        m_listeDernieres->addWidget(ligne);

        if (i < liste.size() - 1 && i < 5) {
            auto *trait = new QFrame;
            trait->setProperty("role", "separateur");
            m_listeDernieres->addWidget(trait);
        }
    }
}

void TableauBordWidget::majPatrimoine()
{
    const Couleurs &c = Theme::couleurs();
    QChart *graphique = remplacerGraphique(m_vuePatrimoine);

    // Douze points, un par fin de mois, jusqu'au mois affiché
    auto *ligne = new QLineSeries(graphique);   // portées par l'aire, détruites avec le graphique
    auto *base = new QLineSeries(graphique);
    QStringList noms;
    QList<QDate> fins;
    double minimum = 0;
    double maximum = 0;
    const QLocale francais(QLocale::French);
    for (int i = 11; i >= 0; i--) {
        const QDate debut = m_mois.addMonths(-i);
        const QDate fin = debut.addMonths(1).addDays(-1);
        const double valeur = m_comptes->patrimoineAu(fin);
        ligne->append(11 - i, valeur);
        base->append(11 - i, 0);
        fins << fin;
        QString nom = francais.toString(debut, "MMM");
        nom[0] = nom[0].toUpper();
        noms << nom;
        minimum = qMin(minimum, valeur);
        maximum = qMax(maximum, valeur);
    }
    // Graduation ronde, prise dans la suite 1, 2, 5, 10, 20, 50... (en milliers)
    const double etendue = qMax(1000.0, maximum - minimum);
    double pas = 1000;
    for (double facteur = 1; pas * 4 < etendue; facteur *= 10) {
        for (double unite : { 1000.0, 2000.0, 5000.0 }) {
            pas = unite * facteur;
            if (pas * 4 >= etendue)
                break;
        }
    }
    const double bas = qFloor(minimum / pas) * pas;

    // L'aire porte la couleur, une ligne à part porte le trait : le contour de l'aire
    // dessinerait aussi le bas et le bord droit
    auto *aire = new QAreaSeries(ligne, base);
    QColor remplissage = c.lime;
    remplissage.setAlpha(Theme::estSombre() ? 70 : 120);
    aire->setBrush(remplissage);
    aire->setPen(Qt::NoPen);
    graphique->addSeries(aire);
    auto *trait = new QLineSeries;
    trait->append(ligne->points());
    trait->setPen(QPen(c.encre, 2.4));
    graphique->addSeries(trait);
    graphique->setMargins(QMargins(0, 8, 18, 0));   // place pour le nom du dernier mois

    QFont police("Outfit");
    police.setPixelSize(12);
    auto *axeMois = new QCategoryAxis;
    axeMois->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    axeMois->setRange(0, 11);
    for (int i = 0; i < noms.size(); i++)
        axeMois->append(noms[i], i);
    axeMois->setLabelsFont(police);
    axeMois->setLabelsColor(c.gris);
    axeMois->setGridLineVisible(false);
    axeMois->setLinePen(QPen(c.bordure));
    graphique->addAxis(axeMois, Qt::AlignBottom);
    aire->attachAxis(axeMois);
    trait->attachAxis(axeMois);

    auto *axeMontants = new QCategoryAxis;
    axeMontants->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    axeMontants->setRange(bas, bas + pas * 4);
    axeMontants->setStartValue(bas);
    for (int i = 0; i <= 4; i++)
        axeMontants->append(Format::nombre(bas + pas * i), bas + pas * i);
    axeMontants->setLabelsFont(police);
    axeMontants->setLabelsColor(c.gris);
    axeMontants->setGridLinePen(QPen(c.bordure, 1, Qt::DashLine));
    axeMontants->setLineVisible(false);
    graphique->addAxis(axeMontants, Qt::AlignLeft);
    aire->attachAxis(axeMontants);
    trait->attachAxis(axeMontants);

    connect(aire, &QAreaSeries::hovered, this, [fins](const QPointF &point, bool dessus) {
        if (!dessus) {
            QToolTip::hideText();
            return;
        }
        const int index = qBound(0, qRound(point.x()), fins.size() - 1);
        QString mois = Format::mois(fins[index]);
        mois[0] = mois[0].toUpper();
        QToolTip::showText(QCursor::pos(), QString("Fin %1").arg(mois));
    });

    const double debutAnnee = ligne->at(0).y();
    const double finAnnee = ligne->at(11).y();
    const double ecart = finAnnee - debutAnnee;
    m_variationPatrimoine->setText("Sur douze mois  "
                                   + Format::montantSigne(ecart, ecart >= 0 ? TypeTransaction::Revenu
                                                                            : TypeTransaction::Depense));
}

void TableauBordWidget::majAVenir()
{
    vider(m_listeAVenir);
    const QDate aujourdhui = QDate::currentDate();
    const QDate limite = aujourdhui.addDays(30);

    struct Passage { QDate date; Echeance echeance; };
    QList<Passage> passages;
    for (const Echeance &e : m_echeances->toutes()) {
        if (!e.estActive())
            continue;
        for (QDate d = e.getProchaineDate(); d <= limite; d = e.dateSuivante(d))
            passages.append({ d, e });
    }
    std::sort(passages.begin(), passages.end(), [](const Passage &a, const Passage &b) { return a.date < b.date; });

    if (passages.isEmpty()) {
        auto *vide = Theme::texte("Rien de prévu dans les trente prochains jours. Le loyer ou le salaire "
                                  "s'ajoutent dans l'écran Échéances.", "sousTitre");
        vide->setWordWrap(true);
        m_listeAVenir->addWidget(vide);
        return;
    }
    for (int i = 0; i < passages.size() && i < 5; i++) {
        const Passage &p = passages[i];
        auto *ligne = new QWidget;
        auto *disposition = new QHBoxLayout(ligne);
        disposition->setContentsMargins(0, 7, 0, 7);
        disposition->setSpacing(10);
        auto *textes = new QVBoxLayout;
        textes->setSpacing(0);
        textes->addWidget(Theme::texte(p.echeance.getDescription(), "etiquetteForte"));
        textes->addWidget(Theme::texte(Format::date(p.date), "etiquette"));
        disposition->addLayout(textes, 1);
        disposition->addWidget(Theme::texte(Format::montantSigne(p.echeance.getMontant(), p.echeance.getType()),
                                            p.echeance.getType() == TypeTransaction::Revenu ? "positif"
                                                                                            : "etiquetteForte"));
        m_listeAVenir->addWidget(ligne);
    }
}

void TableauBordWidget::exporterRapport()
{
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString nom = QString("Cashflood-rapport-%1.pdf").arg(m_mois.toString("yyyy-MM"));
    const QString chemin = QFileDialog::getSaveFileName(this, "Enregistrer le rapport du mois",
                                                        QDir(dossier).filePath(nom), "Document PDF (*.pdf)");
    if (chemin.isEmpty())
        return;

    RapportMensuel rapport(m_comptes, m_transactions, m_categories, m_budgets, m_echeances);
    if (!rapport.exporterPdf(m_mois, chemin)) {
        QMessageBox::warning(this, "Rapport", rapport.derniereErreur());
        return;
    }
    emit message("Rapport enregistré");
    QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
}
