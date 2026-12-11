#include "EcheancesWidget.h"
#include "CalendrierEcheances.h"
#include "DialogEcheance.h"
#include "Format.h"
#include "GestionCompte.h"
#include "GestionnaireCategories.h"
#include "Theme.h"
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QString texteFrequence(Frequence f)
{
    switch (f) {
    case Frequence::Hebdomadaire: return "Chaque semaine";
    case Frequence::Mensuelle:    return "Chaque mois";
    case Frequence::Annuelle:     return "Chaque année";
    }
    return "Chaque mois";
}

// Ramène un montant à son équivalent sur un mois, pour additionner des fréquences différentes
double parMois(const Echeance &e)
{
    switch (e.getFrequence()) {
    case Frequence::Hebdomadaire: return e.getMontant() * 52.0 / 12.0;
    case Frequence::Mensuelle:    return e.getMontant();
    case Frequence::Annuelle:     return e.getMontant() / 12.0;
    }
    return e.getMontant();
}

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

} // namespace

EcheancesWidget::EcheancesWidget(GestionnaireEcheances *echeances, GestionCompte *comptes,
                                 GestionnaireCategories *categories, QWidget *parent)
    : QWidget(parent), m_echeances(echeances), m_comptes(comptes), m_categories(categories)
{
    m_boutonNouvelle = new QPushButton("Nouvelle échéance", this);
    m_boutonNouvelle->setProperty("role", "primaire");
    m_boutonNouvelle->setIcon(Theme::icone("plus", Theme::couleurs().fond));
    m_boutonNouvelle->setIconSize(QSize(16, 16));
    m_boutonNouvelle->setCursor(Qt::PointingHandCursor);
    connect(m_boutonNouvelle, &QPushButton::clicked, this, &EcheancesWidget::nouvelle);

    m_boutonModifier = new QPushButton("Modifier", this);
    m_boutonActive = new QPushButton("Suspendre", this);
    m_boutonSupprimer = new QPushButton("Supprimer", this);
    m_boutonSupprimer->setProperty("role", "danger");
    for (QPushButton *b : { m_boutonModifier, m_boutonActive, m_boutonSupprimer })
        b->setCursor(Qt::PointingHandCursor);
    connect(m_boutonModifier, &QPushButton::clicked, this, &EcheancesWidget::modifier);
    connect(m_boutonActive, &QPushButton::clicked, this, &EcheancesWidget::basculerActive);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &EcheancesWidget::supprimer);

    m_totalMensuel = Theme::texte("", "etiquette", this);
    // Deux vues des mêmes échéances : la liste pour les gérer, le calendrier pour voir le mois
    auto *vueListe = new QPushButton("Liste", this);
    auto *vueCalendrier = new QPushButton("Calendrier", this);
    vueListe->setProperty("position", "debut");
    vueCalendrier->setProperty("position", "fin");
    vueCalendrier->setIcon(Theme::icone("calendrier", Theme::couleurs().gris));
    for (QPushButton *b : { vueListe, vueCalendrier }) {
        b->setProperty("role", "segment");
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setCursor(Qt::PointingHandCursor);
    }
    vueListe->setChecked(true);
    auto *segments = new QHBoxLayout;
    segments->setSpacing(0);
    segments->addWidget(vueListe);
    segments->addWidget(vueCalendrier);

    auto *barre = new QHBoxLayout;
    barre->setSpacing(8);
    barre->addLayout(segments);
    barre->addSpacing(12);
    barre->addWidget(m_totalMensuel, 1);
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonActive);
    barre->addWidget(m_boutonSupprimer);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels({ "Description", "Catégorie", "Compte", "Fréquence",
                                         "Prochaine date", "Montant" });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setIconSize(QSize(12, 12));
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(46);
    QHeaderView *entetes = m_table->horizontalHeader();
    entetes->setHighlightSections(false);
    entetes->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    entetes->setSectionResizeMode(QHeaderView::Fixed);
    entetes->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setColumnWidth(1, 170);
    m_table->setColumnWidth(2, 150);
    m_table->setColumnWidth(3, 140);
    m_table->setColumnWidth(4, 140);
    m_table->setColumnWidth(5, 150);
    m_table->horizontalHeaderItem(5)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &EcheancesWidget::majBoutons);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &EcheancesWidget::modifier);
    auto *touche = new QShortcut(QKeySequence::Delete, m_table);
    touche->setContext(Qt::WidgetShortcut);
    connect(touche, &QShortcut::activated, this, &EcheancesWidget::supprimer);

    m_vide = Theme::texte("Aucune échéance pour l'instant.\n"
                          "Ajoutez votre loyer, votre salaire ou un abonnement : la transaction "
                          "se créera toute seule à chaque date.", "vide", m_table->viewport());
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setWordWrap(true);
    auto *zoneVide = new QVBoxLayout(m_table->viewport());
    zoneVide->addWidget(m_vide);

    // Carte des dépenses qui reviennent sans être encore des échéances
    auto *carte = new QFrame(this);
    carte->setProperty("role", "carte");
    auto *blocCarte = new QVBoxLayout(carte);
    blocCarte->setContentsMargins(22, 18, 22, 18);
    blocCarte->setSpacing(6);
    blocCarte->addWidget(Theme::texte("Dépenses qui reviennent", "section", carte));
    auto *explication = Theme::texte("Même description, même montant à 5 % près, dans au moins trois "
                                     "mois différents sur les six derniers.", "etiquette", carte);
    explication->setWordWrap(true);
    blocCarte->addWidget(explication);
    m_suggestions = new QVBoxLayout;
    m_suggestions->setSpacing(0);
    blocCarte->addSpacing(6);
    blocCarte->addLayout(m_suggestions);

    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(36, 32, 36, 28);
    page->setSpacing(20);
    page->addWidget(Theme::enTete("Échéances",
                                  "Ce qui revient chaque semaine, chaque mois ou chaque année, saisi une seule fois.",
                                  m_boutonNouvelle, this));
    page->addLayout(barre);
    m_calendrier = new CalendrierEcheances(m_echeances, this);
    m_vues = new QStackedWidget(this);
    m_vues->addWidget(m_table);
    m_vues->addWidget(m_calendrier);
    page->addWidget(m_vues, 3);
    connect(vueListe, &QPushButton::clicked, this, [this]() { m_vues->setCurrentIndex(0); majBoutons(); });
    connect(vueCalendrier, &QPushButton::clicked, this, [this]() {
        m_vues->setCurrentIndex(1);
        m_calendrier->rafraichir();
        majBoutons();
    });
    page->addWidget(carte, 0);

    rafraichir();
}

int EcheancesWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || !m_table->item(ligne, 0) || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

void EcheancesWidget::rafraichir()
{
    if (m_calendrier)
        m_calendrier->rafraichir();
    const int conserve = idSelectionne();
    const Couleurs &c = Theme::couleurs();

    QHash<int, Categorie> categories;
    for (const Categorie &cat : m_categories->toutes())
        categories.insert(cat.getId(), cat);
    QHash<int, QString> comptes;
    for (const Compte &compte : m_comptes->consulterComptes())
        comptes.insert(compte.getId(), compte.getNom());

    const QList<Echeance> liste = m_echeances->toutes();
    double sorties = 0;
    double entrees = 0;
    m_table->setRowCount(0);
    for (const Echeance &e : liste) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);
        const QColor texte = e.estActive() ? c.encre : c.gris;

        auto *description = new QTableWidgetItem(e.getDescription());
        description->setData(Qt::UserRole, e.getId());
        description->setForeground(texte);
        if (!e.estActive())
            description->setText(e.getDescription() + "  (suspendue)");
        const Categorie cat = categories.value(e.getCategorieId());
        auto *categorie = new QTableWidgetItem(Theme::pastille(QColor(cat.getCouleur())), cat.getNom());
        auto *compte = new QTableWidgetItem(comptes.value(e.getCompteId()));
        compte->setForeground(c.gris);
        auto *frequence = new QTableWidgetItem(texteFrequence(e.getFrequence()));
        frequence->setForeground(c.gris);
        auto *date = new QTableWidgetItem(e.estActive() ? Format::date(e.getProchaineDate()) : "Suspendue");
        date->setForeground(texte);
        auto *montant = new QTableWidgetItem(Format::montantSigne(e.getMontant(), e.getType()));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        montant->setForeground(e.getType() == TypeTransaction::Revenu ? c.vert : texte);

        m_table->setItem(ligne, 0, description);
        m_table->setItem(ligne, 1, categorie);
        m_table->setItem(ligne, 2, compte);
        m_table->setItem(ligne, 3, frequence);
        m_table->setItem(ligne, 4, date);
        m_table->setItem(ligne, 5, montant);
        if (e.getId() == conserve)
            m_table->selectRow(ligne);

        if (e.estActive()) {
            if (e.getType() == TypeTransaction::Revenu)
                entrees += parMois(e);
            else
                sorties += parMois(e);
        }
    }
    m_vide->setVisible(liste.isEmpty());
    m_totalMensuel->setText(liste.isEmpty()
                                ? QString("Aucune échéance")
                                : QString("Par mois, environ %1 qui entrent et %2 qui sortent")
                                      .arg(Format::montant(entrees), Format::montant(sorties)));

    const bool aDesComptes = !m_comptes->comptesActifs().isEmpty();
    m_boutonNouvelle->setEnabled(aDesComptes);
    m_boutonNouvelle->setToolTip(aDesComptes ? QString() : "Créez d'abord un compte");
    majBoutons();
    majSuggestions();
}

void EcheancesWidget::majSuggestions()
{
    vider(m_suggestions);
    const QList<Recurrence> liste = m_echeances->detecter(QDate::currentDate());
    if (liste.isEmpty()) {
        m_suggestions->addWidget(Theme::texte("Rien de répété pour l'instant.", "sousTitre"));
        return;
    }

    QHash<int, QString> nomsCategories;
    for (const Categorie &cat : m_categories->toutes())
        nomsCategories.insert(cat.getId(), cat.getNom());

    for (int i = 0; i < liste.size() && i < 4; i++) {
        const Recurrence r = liste[i];
        auto *ligne = new QWidget;
        auto *disposition = new QHBoxLayout(ligne);
        disposition->setContentsMargins(0, 6, 0, 6);
        disposition->setSpacing(12);
        auto *textes = new QVBoxLayout;
        textes->setSpacing(0);
        textes->addWidget(Theme::texte(r.description, "etiquetteForte"));
        textes->addWidget(Theme::texte(QString("%1, environ %2, vue %3 mois sur 6, dernière fois le %4")
                                           .arg(nomsCategories.value(r.categorieId), Format::montant(r.montant))
                                           .arg(r.occurrences)
                                           .arg(Format::date(r.derniereDate)),
                                       "etiquette"));
        disposition->addLayout(textes, 1);
        auto *bouton = new QPushButton("En faire une échéance");
        bouton->setProperty("role", "discret");
        bouton->setCursor(Qt::PointingHandCursor);
        connect(bouton, &QPushButton::clicked, this, [this, r]() {
            Echeance e;
            e.setDescription(r.description);
            e.setMontant(r.montant);
            e.setCompteId(r.compteId);
            e.setCategorieId(r.categorieId);
            e.setType(TypeTransaction::Depense);
            e.setFrequence(Frequence::Mensuelle);
            e.setProchaineDate(r.derniereDate.addMonths(1));
            DialogEcheance dialogue(m_comptes, m_categories, this);
            dialogue.remplir(e, false);
            if (dialogue.exec() == QDialog::Accepted)
                enregistrer(dialogue.echeance(), true);
        });
        disposition->addWidget(bouton);
        m_suggestions->addWidget(ligne);
    }
}

void EcheancesWidget::majBoutons()
{
    // Les boutons agissent sur la ligne choisie : sans liste affichée, il n'y a rien à choisir
    const int id = (m_vues && m_vues->currentIndex() == 1) ? -1 : idSelectionne();
    m_boutonModifier->setEnabled(id > 0);
    m_boutonSupprimer->setEnabled(id > 0);
    m_boutonActive->setEnabled(id > 0);
    const auto e = id > 0 ? m_echeances->trouver(id) : std::nullopt;
    m_boutonActive->setText(e && !e->estActive() ? "Reprendre" : "Suspendre");
}

void EcheancesWidget::enregistrer(const Echeance &e, bool creation)
{
    Echeance copie = e;
    const bool ok = creation ? m_echeances->creer(copie) : m_echeances->modifier(copie);
    if (!ok) {
        QMessageBox::warning(this, "Échéance", m_echeances->derniereErreur());
        return;
    }
    // Une date déjà passée crée tout de suite les transactions en retard
    const int creees = m_echeances->appliquer(QDate::currentDate());
    rafraichir();
    emit donneesModifiees();
    if (creees > 0)
        emit message(QString("Échéance enregistrée, %1 transaction%2 créée%2").arg(creees).arg(creees > 1 ? "s" : ""));
    else
        emit message("Échéance enregistrée");
}

void EcheancesWidget::nouvelle()
{
    if (m_comptes->comptesActifs().isEmpty())
        return;
    DialogEcheance dialogue(m_comptes, m_categories, this);
    if (dialogue.exec() == QDialog::Accepted)
        enregistrer(dialogue.echeance(), true);
}

void EcheancesWidget::modifier()
{
    const auto e = m_echeances->trouver(idSelectionne());
    if (!e)
        return;
    DialogEcheance dialogue(m_comptes, m_categories, this);
    dialogue.remplir(*e, true);
    if (dialogue.exec() == QDialog::Accepted)
        enregistrer(dialogue.echeance(), false);
}

void EcheancesWidget::basculerActive()
{
    auto e = m_echeances->trouver(idSelectionne());
    if (!e)
        return;
    e->setActive(!e->estActive());
    enregistrer(*e, false);
}

void EcheancesWidget::supprimer()
{
    const auto e = m_echeances->trouver(idSelectionne());
    if (!e)
        return;
    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Question);
    boite.setWindowTitle("Supprimer l'échéance");
    boite.setText(QString("Supprimer l'échéance %1 ?").arg(e->getDescription()));
    boite.setInformativeText("Les transactions déjà créées restent dans l'historique.");
    QPushButton *oui = boite.addButton("Supprimer", QMessageBox::DestructiveRole);
    oui->setProperty("role", "danger");
    QPushButton *non = boite.addButton("Annuler", QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();
    if (boite.clickedButton() != oui)
        return;
    if (!m_echeances->supprimer(e->getId())) {
        QMessageBox::warning(this, "Échéance", m_echeances->derniereErreur());
        return;
    }
    rafraichir();
    emit message("Échéance supprimée");
}
