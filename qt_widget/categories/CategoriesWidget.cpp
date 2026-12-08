#include "CategoriesWidget.h"
#include "Format.h"
#include "Theme.h"
#include <QColorDialog>
#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

CategoriesWidget::CategoriesWidget(GestionnaireCategories *gestion, QWidget *parent)
    : QWidget(parent), m_gestion(gestion)
{
    // Liste (K4)
    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({"Nom", "Type", "Transactions"});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setIconSize(QSize(12, 12));
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(46);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->setColumnWidth(1, 130);
    m_table->setColumnWidth(2, 130);

    // Formulaire (K1, K2), dans une carte à droite de la liste
    auto *carteFormulaire = new QFrame(this);
    carteFormulaire->setProperty("role", "carte");
    m_titreFormulaire = Theme::texte("Nouvelle catégorie", "section", carteFormulaire);

    m_nom = new QLineEdit(carteFormulaire);
    m_nom->setPlaceholderText("Ex. : Alimentation");
    m_nom->setMaxLength(40);
    m_type = new QComboBox(carteFormulaire);
    m_type->addItem("Dépense", static_cast<int>(TypeTransaction::Depense));
    m_type->addItem("Revenu", static_cast<int>(TypeTransaction::Revenu));
    m_boutonCouleur = new QPushButton(carteFormulaire);
    m_boutonCouleur->setCursor(Qt::PointingHandCursor);
    m_boutonCouleur->setIconSize(QSize(16, 16));
    majBoutonCouleur();

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(14);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Nom", carteFormulaire), m_nom);
    formulaire->addRow(Theme::etiquetteChamp("Type", carteFormulaire), m_type);
    formulaire->addRow(Theme::etiquetteChamp("Couleur", carteFormulaire), m_boutonCouleur);

    auto *boutonAjouter = new QPushButton("Ajouter", carteFormulaire);
    boutonAjouter->setProperty("role", "primaire");
    m_boutonModifier = new QPushButton("Modifier", carteFormulaire);
    m_boutonSupprimer = new QPushButton("Supprimer", carteFormulaire);
    m_boutonSupprimer->setProperty("role", "danger");
    auto *ligneBoutons = new QHBoxLayout;
    ligneBoutons->setSpacing(8);
    for (QPushButton *bouton : {boutonAjouter, m_boutonModifier, m_boutonSupprimer}) {
        bouton->setCursor(Qt::PointingHandCursor);
        ligneBoutons->addWidget(bouton);
    }

    auto *blocFormulaire = new QVBoxLayout(carteFormulaire);
    blocFormulaire->setContentsMargins(22, 20, 22, 20);
    blocFormulaire->setSpacing(16);
    blocFormulaire->addWidget(m_titreFormulaire);
    blocFormulaire->addLayout(formulaire);
    blocFormulaire->addLayout(ligneBoutons);

    // Total sur une période (K5)
    auto *carteTotal = new QFrame(this);
    carteTotal->setProperty("role", "carte");
    const QDate aujourdhui = QDate::currentDate();
    m_debut = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), 1), carteTotal);
    m_fin   = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), aujourdhui.daysInMonth()), carteTotal);
    for (QDateEdit *d : {m_debut, m_fin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat("dd/MM/yyyy");
    }
    m_boutonTotal = new QPushButton("Calculer", carteTotal);
    m_boutonTotal->setCursor(Qt::PointingHandCursor);
    m_total = Theme::texte("", "chiffre", carteTotal);

    auto *ligneDates = new QHBoxLayout;
    ligneDates->setSpacing(8);
    ligneDates->addWidget(Theme::texte("Du", "etiquette", carteTotal));
    ligneDates->addWidget(m_debut, 1);
    ligneDates->addWidget(Theme::texte("au", "etiquette", carteTotal));
    ligneDates->addWidget(m_fin, 1);

    auto *blocTotal = new QVBoxLayout(carteTotal);
    blocTotal->setContentsMargins(22, 20, 22, 20);
    blocTotal->setSpacing(12);
    blocTotal->addWidget(Theme::texte("Total sur une période", "section", carteTotal));
    blocTotal->addLayout(ligneDates);
    auto *ligneResultat = new QHBoxLayout;
    ligneResultat->addWidget(m_total, 1);
    ligneResultat->addWidget(m_boutonTotal);
    blocTotal->addLayout(ligneResultat);

    auto *colonneDroite = new QVBoxLayout;
    colonneDroite->setSpacing(20);
    colonneDroite->addWidget(carteFormulaire);
    colonneDroite->addWidget(carteTotal);
    colonneDroite->addStretch(1);
    carteFormulaire->setFixedWidth(360);
    carteTotal->setFixedWidth(360);

    auto *corps = new QHBoxLayout;
    corps->setSpacing(20);
    corps->addWidget(m_table, 1);
    corps->addLayout(colonneDroite);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(36, 32, 36, 28);
    principal->setSpacing(20);
    principal->addWidget(Theme::enTete("Catégories",
                                       "Chaque transaction porte une catégorie. Sa couleur la suit "
                                       "dans les listes et les graphiques.", nullptr, this));
    principal->addLayout(corps, 1);

    connect(m_boutonCouleur,   &QPushButton::clicked, this, &CategoriesWidget::choisirCouleur);
    connect(boutonAjouter,     &QPushButton::clicked, this, &CategoriesWidget::ajouter);
    connect(m_boutonModifier,  &QPushButton::clicked, this, &CategoriesWidget::modifier);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &CategoriesWidget::supprimer);
    connect(m_boutonTotal,     &QPushButton::clicked, this, &CategoriesWidget::calculerTotal);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &CategoriesWidget::surSelection);

    rafraichir();
}

// Le bouton montre la couleur choisie et son code
void CategoriesWidget::majBoutonCouleur()
{
    m_boutonCouleur->setIcon(Theme::pastille(QColor(m_couleur)));
    m_boutonCouleur->setText("  " + m_couleur.toUpper());
}

void CategoriesWidget::majBoutons()
{
    const bool choisie = idSelectionne() > 0;
    const int ligne = m_table->currentRow();
    const bool reservee = choisie && m_table->item(ligne, 0)->data(Qt::UserRole + 1).toBool();
    m_boutonModifier->setEnabled(choisie && !reservee);
    m_boutonSupprimer->setEnabled(choisie && !reservee);
    m_boutonTotal->setEnabled(choisie);
    m_boutonTotal->setToolTip(choisie ? QString() : "Sélectionnez une catégorie dans la liste");
    m_titreFormulaire->setText(choisie ? "Modifier la catégorie" : "Nouvelle catégorie");
}

void CategoriesWidget::choisirCouleur()
{
    const QColor choisie = QColorDialog::getColor(QColor(m_couleur), this, "Couleur de la catégorie");
    if (choisie.isValid()) {
        m_couleur = choisie.name();   // #rrggbb
        majBoutonCouleur();
    }
}

Categorie CategoriesWidget::depuisFormulaire() const
{
    Categorie c;
    c.setId(idSelectionne());
    c.setNom(m_nom->text().trimmed());
    c.setType(static_cast<TypeTransaction>(m_type->currentData().toInt()));
    c.setCouleur(m_couleur);
    return c;
}

int CategoriesWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

void CategoriesWidget::rafraichir()
{
    const Couleurs &couleurs = Theme::couleurs();
    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Categorie &c : m_gestion->toutes()) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        auto *itemNom = new QTableWidgetItem(Theme::pastille(QColor(c.getCouleur())), c.getNom());
        itemNom->setData(Qt::UserRole, c.getId());
        itemNom->setData(Qt::UserRole + 1, c.estInterne());
        if (c.estInterne()) {
            itemNom->setText(c.getNom() + "  (réservée aux virements)");
            itemNom->setForeground(couleurs.gris);
            itemNom->setToolTip("Créée par l'application pour les virements entre comptes. "
                                "Elle ne compte pas dans les statistiques et ne se modifie pas.");
        }
        auto *itemType = new QTableWidgetItem(c.getType() == TypeTransaction::Revenu ? "Revenu" : "Dépense");
        itemType->setForeground(c.getType() == TypeTransaction::Revenu ? couleurs.vert : couleurs.gris);
        auto *itemNombre = new QTableWidgetItem(QString::number(m_gestion->nombreTransactions(c.getId())));
        itemNombre->setForeground(couleurs.gris);

        m_table->setItem(ligne, 0, itemNom);
        m_table->setItem(ligne, 1, itemType);
        m_table->setItem(ligne, 2, itemNombre);
    }
    m_table->blockSignals(false);
    Theme::changerRole(m_total, "etiquette");
    m_total->setText("Choisissez une catégorie dans la liste.");
    majBoutons();
}

void CategoriesWidget::surSelection()
{
    majBoutons();
    const int id = idSelectionne();
    if (id < 0)
        return;
    if (const auto c = m_gestion->trouver(id)) {
        m_nom->setText(c->getNom());
        m_type->setCurrentIndex(m_type->findData(static_cast<int>(c->getType())));
        m_couleur = c->getCouleur();
        majBoutonCouleur();
    }
    calculerTotal();
}

void CategoriesWidget::ajouter()
{
    Categorie c = depuisFormulaire();
    c.setId(-1);
    if (!m_gestion->creer(c)) {
        QMessageBox::warning(this, "Catégorie", m_gestion->derniereErreur());
        return;
    }
    m_nom->clear();
    rafraichir();
    emit categoriesChanged();
}

void CategoriesWidget::modifier()
{
    if (idSelectionne() < 0)
        return;
    if (!m_gestion->modifier(depuisFormulaire())) {
        QMessageBox::warning(this, "Catégorie", m_gestion->derniereErreur());
        return;
    }
    rafraichir();
    emit categoriesChanged();
}

void CategoriesWidget::supprimer()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Question);
    boite.setWindowTitle("Supprimer la catégorie");
    boite.setText(QString("Supprimer la catégorie %1 ?").arg(m_nom->text()));
    boite.setInformativeText("Une catégorie utilisée par une transaction ou un budget ne peut pas être supprimée.");
    QPushButton *oui = boite.addButton("Supprimer", QMessageBox::DestructiveRole);
    oui->setProperty("role", "danger");
    QPushButton *non = boite.addButton("Annuler", QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();
    if (boite.clickedButton() != oui)
        return;

    if (!m_gestion->supprimer(id)) {
        QMessageBox::warning(this, "Catégorie", m_gestion->derniereErreur());
        return;
    }
    m_nom->clear();
    rafraichir();
    emit categoriesChanged();
}

void CategoriesWidget::calculerTotal()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    if (m_debut->date() > m_fin->date()) {
        QMessageBox::warning(this, "Total", "La date de début doit précéder la date de fin.");
        return;
    }
    const double total = m_gestion->totalParCategorie(id, m_debut->date(), m_fin->date());
    Theme::changerRole(m_total, "chiffre");
    m_total->setText(Format::montant(total));
}
