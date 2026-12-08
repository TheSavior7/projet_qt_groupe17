#include "ObjectifsWidget.h"
#include "DialogObjectif.h"
#include "Format.h"
#include "GestionCompte.h"
#include "Simulateur.h"
#include "Theme.h"
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QShortcut>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QDoubleSpinBox *champ(double maximum, int decimales, const QString &suffixe, QWidget *parent)
{
    auto *c = new QDoubleSpinBox(parent);
    c->setRange(0, maximum);
    c->setDecimals(decimales);
    c->setSuffix(suffixe);
    c->setGroupSeparatorShown(true);
    c->setButtonSymbols(QAbstractSpinBox::NoButtons);
    return c;
}

QString pourcent(double valeur)
{
    return QLocale(QLocale::French).toString(valeur, 'f', 1) + " %";
}

} // namespace

ObjectifsWidget::ObjectifsWidget(GestionnaireObjectifs *objectifs, GestionCompte *comptes, QWidget *parent)
    : QWidget(parent), m_objectifs(objectifs), m_comptes(comptes)
{
    m_boutonNouveau = new QPushButton("Nouvel objectif", this);
    m_boutonNouveau->setProperty("role", "primaire");
    m_boutonNouveau->setIcon(Theme::icone("plus", Theme::couleurs().fond));
    m_boutonNouveau->setIconSize(QSize(16, 16));
    m_boutonNouveau->setCursor(Qt::PointingHandCursor);
    connect(m_boutonNouveau, &QPushButton::clicked, this, &ObjectifsWidget::nouveau);

    m_boutonModifier = new QPushButton("Modifier", this);
    m_boutonSupprimer = new QPushButton("Supprimer", this);
    m_boutonSupprimer->setProperty("role", "danger");
    for (QPushButton *b : { m_boutonModifier, m_boutonSupprimer })
        b->setCursor(Qt::PointingHandCursor);
    connect(m_boutonModifier, &QPushButton::clicked, this, &ObjectifsWidget::modifier);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &ObjectifsWidget::supprimer);
    auto *barre = new QHBoxLayout;
    barre->setSpacing(8);
    barre->addStretch(1);
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({ "Objectif", "Avancement", "Réuni", "Échéance", "Par mois" });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(62);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QHeaderView *entetes = m_table->horizontalHeader();
    entetes->setHighlightSections(false);
    entetes->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    entetes->setSectionResizeMode(QHeaderView::Fixed);
    entetes->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setColumnWidth(1, 200);
    m_table->setColumnWidth(2, 190);
    m_table->setColumnWidth(3, 130);
    m_table->setColumnWidth(4, 150);
    for (int colonne : { 2, 4 })
        m_table->horizontalHeaderItem(colonne)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &ObjectifsWidget::majBoutons);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &ObjectifsWidget::modifier);
    auto *touche = new QShortcut(QKeySequence::Delete, m_table);
    touche->setContext(Qt::WidgetShortcut);
    connect(touche, &QShortcut::activated, this, &ObjectifsWidget::supprimer);

    m_vide = Theme::texte("Aucun objectif pour l'instant.\n"
                          "Une épargne de précaution de trois mois de dépenses est un bon premier objectif.",
                          "vide", m_table->viewport());
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setWordWrap(true);
    auto *zoneVide = new QVBoxLayout(m_table->viewport());
    zoneVide->addWidget(m_vide);

    // La liste en haut, le simulateur en bas sur toute la largeur
    auto *corps = new QVBoxLayout;
    corps->setSpacing(12);
    corps->addLayout(barre);
    corps->addWidget(m_table, 1);
    corps->addSpacing(8);
    corps->addWidget(construireSimulateur());

    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(36, 32, 36, 28);
    page->setSpacing(20);
    page->addWidget(Theme::enTete("Objectifs",
                                  "Une somme à réunir avant une date, suivie sur le solde d'un compte.",
                                  m_boutonNouveau, this));
    page->addLayout(corps, 1);

    rafraichir();
    simuler();
}

QWidget *ObjectifsWidget::construireSimulateur()
{
    auto *carte = new QFrame(this);
    carte->setProperty("role", "carte");

    m_capital = champ(1e12, 0, " F CFA", carte);
    m_capital->setSingleStep(10000);
    m_capital->setValue(100000);
    m_versement = champ(1e10, 0, " F CFA", carte);
    m_versement->setSingleStep(5000);
    m_versement->setValue(25000);
    m_rendement = champ(30, 1, " %", carte);
    m_rendement->setValue(3.5);
    m_inflation = champ(30, 1, " %", carte);
    m_inflation->setValue(2.0);
    m_duree = new QSpinBox(carte);
    m_duree->setRange(1, 40);
    m_duree->setValue(5);
    m_duree->setSuffix(" ans");
    m_duree->setButtonSymbols(QAbstractSpinBox::NoButtons);

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(14);
    formulaire->setVerticalSpacing(10);
    formulaire->addRow(Theme::etiquetteChamp("Capital de départ", carte), m_capital);
    formulaire->addRow(Theme::etiquetteChamp("Chaque mois", carte), m_versement);
    formulaire->addRow(Theme::etiquetteChamp("Rendement par an", carte), m_rendement);
    formulaire->addRow(Theme::etiquetteChamp("Inflation par an", carte), m_inflation);
    formulaire->addRow(Theme::etiquetteChamp("Durée", carte), m_duree);

    m_valeurNominale = Theme::texte("", "chiffre", carte);
    m_valeurReelle = Theme::texte("", "etiquetteForte", carte);
    m_totalVerse = Theme::texte("", "etiquette", carte);
    m_rendementReel = Theme::texte("", "etiquette", carte);
    m_rendementReel->setWordWrap(true);

    // Les hypothèses à gauche, le résultat à droite
    auto *resultats = new QVBoxLayout;
    resultats->setSpacing(8);
    resultats->addWidget(Theme::texte("Sur le compte à la fin", "etiquette", carte));
    resultats->addWidget(m_valeurNominale);
    resultats->addWidget(m_valeurReelle);
    resultats->addWidget(m_totalVerse);
    resultats->addWidget(m_rendementReel);
    resultats->addStretch(1);

    auto *colonnes = new QHBoxLayout;
    colonnes->setSpacing(48);
    colonnes->addLayout(formulaire, 1);
    colonnes->addLayout(resultats, 1);

    auto *bloc = new QVBoxLayout(carte);
    bloc->setContentsMargins(24, 20, 24, 22);
    bloc->setSpacing(14);
    auto *titre = Theme::texte("Simulateur d'épargne", "section", carte);
    auto *explication = Theme::texte("Que deviendrait une somme placée, avec un versement chaque mois ? "
                                     "Le résultat est aussi donné en francs d'aujourd'hui, inflation retirée.",
                                     "etiquette", carte);
    explication->setWordWrap(true);
    bloc->addWidget(titre);
    bloc->addWidget(explication);
    bloc->addLayout(colonnes);

    for (QDoubleSpinBox *c : { m_capital, m_versement, m_rendement, m_inflation })
        connect(c, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ObjectifsWidget::simuler);
    connect(m_duree, QOverload<int>::of(&QSpinBox::valueChanged), this, &ObjectifsWidget::simuler);
    return carte;
}

void ObjectifsWidget::simuler()
{
    const Projection p = Simulateur::projeter(m_capital->value(), m_versement->value(), m_rendement->value(),
                                              m_inflation->value(), m_duree->value());
    m_valeurNominale->setText(Format::montant(p.valeurNominale));
    m_valeurReelle->setText(Format::montant(p.valeurReelle) + " en francs d'aujourd'hui");
    m_totalVerse->setText("Dont " + Format::montant(p.totalVerse) + " versés de votre poche");
    m_rendementReel->setText("Rendement réel : " + pourcent(p.rendementReel)
                             + " par an, une fois l'inflation retirée");
}

int ObjectifsWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || !m_table->item(ligne, 0) || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

void ObjectifsWidget::rafraichir()
{
    const int conserve = idSelectionne();
    const Couleurs &c = Theme::couleurs();
    const QDate aujourdhui = QDate::currentDate();

    QHash<int, QString> comptes;
    for (const Compte &compte : m_comptes->consulterComptes())
        comptes.insert(compte.getId(), compte.getNom());

    const QList<Objectif> liste = m_objectifs->tous();
    m_table->setRowCount(0);
    for (const Objectif &o : liste) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);
        const double reuni = m_objectifs->dejaReuni(o);
        const double taux = m_objectifs->pourcentage(o);
        const bool atteint = reuni >= o.getCible();

        // Nom en gras, compte en dessous
        auto *nom = new QTableWidgetItem(o.getNom() + "\n" + comptes.value(o.getCompteId()));
        nom->setData(Qt::UserRole, o.getId());
        m_table->setItem(ligne, 0, nom);

        auto *cellule = new QWidget;
        auto *disposition = new QHBoxLayout(cellule);
        disposition->setContentsMargins(0, 0, 12, 0);
        disposition->setSpacing(8);
        auto *barreProgres = new QProgressBar;
        barreProgres->setRange(0, 100);
        barreProgres->setValue(qRound(taux));
        barreProgres->setTextVisible(false);
        barreProgres->setMinimumWidth(40);
        disposition->addWidget(barreProgres, 1);
        disposition->addWidget(Theme::texte(QLocale(QLocale::French).toString(taux, 'f', 0) + " %", "etiquette"));
        m_table->setCellWidget(ligne, 1, cellule);

        auto *montant = new QTableWidgetItem(Format::montant(reuni) + "\nsur " + Format::montant(o.getCible()));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 2, montant);

        auto *date = new QTableWidgetItem(Format::date(o.getEcheance()));
        date->setForeground(c.gris);
        m_table->setItem(ligne, 3, date);

        QString texteMois;
        QColor couleurMois = c.encre;
        if (atteint) {
            texteMois = "Atteint";
            couleurMois = c.vert;
        } else if (m_objectifs->moisRestants(o, aujourdhui) == 0) {
            texteMois = "Date passée";
            couleurMois = c.rouge;
        } else {
            texteMois = Format::montant(m_objectifs->parMois(o, aujourdhui));
        }
        auto *parMois = new QTableWidgetItem(texteMois);
        parMois->setForeground(couleurMois);
        parMois->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 4, parMois);

        if (o.getId() == conserve)
            m_table->selectRow(ligne);
    }
    m_vide->setVisible(liste.isEmpty());

    const bool aDesComptes = !m_comptes->comptesActifs().isEmpty();
    m_boutonNouveau->setEnabled(aDesComptes);
    m_boutonNouveau->setToolTip(aDesComptes ? QString() : "Créez d'abord un compte");
    majBoutons();
}

void ObjectifsWidget::majBoutons()
{
    const bool choisi = idSelectionne() > 0;
    m_boutonModifier->setEnabled(choisi);
    m_boutonSupprimer->setEnabled(choisi);
}

void ObjectifsWidget::nouveau()
{
    if (m_comptes->comptesActifs().isEmpty())
        return;
    DialogObjectif dialogue(m_comptes, this);
    if (dialogue.exec() != QDialog::Accepted)
        return;
    Objectif o = dialogue.objectif();
    if (!m_objectifs->creer(o)) {
        QMessageBox::warning(this, "Objectif", m_objectifs->derniereErreur());
        return;
    }
    rafraichir();
    emit message("Objectif ajouté");
}

void ObjectifsWidget::modifier()
{
    const auto o = m_objectifs->trouver(idSelectionne());
    if (!o)
        return;
    DialogObjectif dialogue(m_comptes, this);
    dialogue.remplir(*o);
    if (dialogue.exec() != QDialog::Accepted)
        return;
    if (!m_objectifs->modifier(dialogue.objectif())) {
        QMessageBox::warning(this, "Objectif", m_objectifs->derniereErreur());
        return;
    }
    rafraichir();
    emit message("Objectif modifié");
}

void ObjectifsWidget::supprimer()
{
    const auto o = m_objectifs->trouver(idSelectionne());
    if (!o)
        return;
    if (QMessageBox::question(this, "Supprimer l'objectif",
                              QString("Supprimer l'objectif %1 ? L'argent du compte n'est pas touché.")
                                  .arg(o->getNom()),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    if (!m_objectifs->supprimer(o->getId())) {
        QMessageBox::warning(this, "Objectif", m_objectifs->derniereErreur());
        return;
    }
    rafraichir();
    emit message("Objectif supprimé");
}
