#include "CategoriesWidget.h"
#include <QColorDialog>
#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

CategoriesWidget::CategoriesWidget(GestionnaireCategories *gestion, QWidget *parent)
    : QWidget(parent), m_gestion(gestion)
{
    // --- Liste (K4) ---
    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({"Nom", "Type", "Couleur"});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->hide();

    // --- Formulaire (K1, K2) ---
    m_nom = new QLineEdit(this);
    m_nom->setPlaceholderText("Ex. : Alimentation");
    m_type = new QComboBox(this);
    m_type->addItem("Dépense", "depense");
    m_type->addItem("Revenu", "revenu");
    m_boutonCouleur = new QPushButton("Choisir…", this);
    majBoutonCouleur();

    auto *formulaire = new QFormLayout;
    formulaire->addRow("Nom", m_nom);
    formulaire->addRow("Type", m_type);
    formulaire->addRow("Couleur", m_boutonCouleur);

    auto *boutonAjouter    = new QPushButton("Ajouter", this);
    auto *boutonModifier   = new QPushButton("Modifier", this);
    auto *boutonSupprimer  = new QPushButton("Supprimer", this);
    auto *ligneBoutons = new QHBoxLayout;
    ligneBoutons->addWidget(boutonAjouter);
    ligneBoutons->addWidget(boutonModifier);
    ligneBoutons->addWidget(boutonSupprimer);

    // --- Total sur une période (K5) ---
    auto *groupeTotal = new QGroupBox("Total par catégorie sur une période", this);
    const QDate aujourdhui = QDate::currentDate();
    m_debut = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), 1), this);
    m_fin   = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), aujourdhui.daysInMonth()), this);
    for (QDateEdit *d : {m_debut, m_fin}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat("dd/MM/yyyy");
    }
    auto *boutonTotal = new QPushButton("Calculer", this);
    m_total = new QLabel("—", this);
    auto *ligneTotal = new QHBoxLayout(groupeTotal);
    ligneTotal->addWidget(new QLabel("Du"));
    ligneTotal->addWidget(m_debut);
    ligneTotal->addWidget(new QLabel("au"));
    ligneTotal->addWidget(m_fin);
    ligneTotal->addWidget(boutonTotal);
    ligneTotal->addWidget(m_total, 1);

    auto *principal = new QVBoxLayout(this);
    principal->addWidget(m_table, 1);
    principal->addLayout(formulaire);
    principal->addLayout(ligneBoutons);
    principal->addWidget(groupeTotal);

    connect(m_boutonCouleur, &QPushButton::clicked, this, &CategoriesWidget::choisirCouleur);
    connect(boutonAjouter,   &QPushButton::clicked, this, &CategoriesWidget::ajouter);
    connect(boutonModifier,  &QPushButton::clicked, this, &CategoriesWidget::modifier);
    connect(boutonSupprimer, &QPushButton::clicked, this, &CategoriesWidget::supprimer);
    connect(boutonTotal,     &QPushButton::clicked, this, &CategoriesWidget::calculerTotal);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &CategoriesWidget::surSelection);

    rafraichir();
}

void CategoriesWidget::majBoutonCouleur()
{
    m_boutonCouleur->setStyleSheet(QString("background-color: %1;").arg(m_couleur));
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
    c.id      = idSelectionne();
    c.nom     = m_nom->text().trimmed();
    c.type    = m_type->currentData().toString();
    c.couleur = m_couleur;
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
    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Categorie &c : m_gestion->toutes()) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        auto *itemNom = new QTableWidgetItem(c.nom);
        itemNom->setData(Qt::UserRole, c.id);
        auto *itemType = new QTableWidgetItem(c.type == "revenu" ? "Revenu" : "Dépense");
        auto *itemCouleur = new QTableWidgetItem(c.couleur);
        itemCouleur->setBackground(QColor(c.couleur));
        itemCouleur->setForeground(QColor(c.couleur).lightness() < 128 ? Qt::white : Qt::black);

        m_table->setItem(ligne, 0, itemNom);
        m_table->setItem(ligne, 1, itemType);
        m_table->setItem(ligne, 2, itemCouleur);
    }
    m_table->blockSignals(false);
    m_total->setText("—");
}

void CategoriesWidget::surSelection()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    if (const auto c = m_gestion->trouver(id)) {
        m_nom->setText(c->nom);
        m_type->setCurrentIndex(m_type->findData(c->type));
        m_couleur = c->couleur;
        majBoutonCouleur();
    }
    m_total->setText("—");
}

void CategoriesWidget::ajouter()
{
    Categorie c = depuisFormulaire();
    c.id = -1;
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
    if (idSelectionne() < 0) {
        QMessageBox::information(this, "Catégorie", "Sélectionne d'abord une catégorie dans la liste.");
        return;
    }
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
    if (id < 0) {
        QMessageBox::information(this, "Catégorie", "Sélectionne d'abord une catégorie dans la liste.");
        return;
    }
    if (QMessageBox::question(this, "Supprimer", "Supprimer cette catégorie ?") != QMessageBox::Yes)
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
    if (id < 0) {
        QMessageBox::information(this, "Total", "Sélectionne d'abord une catégorie dans la liste.");
        return;
    }
    if (m_debut->date() > m_fin->date()) {
        QMessageBox::warning(this, "Total", "La date de début doit précéder la date de fin.");
        return;
    }
    const double total = m_gestion->totalParCategorie(id, m_debut->date(), m_fin->date());
    m_total->setText(QLocale().toString(total, 'f', 0) + " F");
}
