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
    m_type->addItem("Dépense", static_cast<int>(TypeTransaction::Depense));
    m_type->addItem("Revenu", static_cast<int>(TypeTransaction::Revenu));
    m_boutonCouleur = new QPushButton("Choisir...", this);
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
    m_total = new QLabel("-", this);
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
    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Categorie &c : m_gestion->toutes()) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        auto *itemNom = new QTableWidgetItem(c.getNom());
        itemNom->setData(Qt::UserRole, c.getId());
        auto *itemType = new QTableWidgetItem(c.getType() == TypeTransaction::Revenu ? "Revenu" : "Dépense");
        auto *itemCouleur = new QTableWidgetItem(c.getCouleur());
        itemCouleur->setBackground(QColor(c.getCouleur()));
        itemCouleur->setForeground(QColor(c.getCouleur()).lightness() < 128 ? Qt::white : Qt::black);

        m_table->setItem(ligne, 0, itemNom);
        m_table->setItem(ligne, 1, itemType);
        m_table->setItem(ligne, 2, itemCouleur);
    }
    m_table->blockSignals(false);
    m_total->setText("-");
}

void CategoriesWidget::surSelection()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    if (const auto c = m_gestion->trouver(id)) {
        m_nom->setText(c->getNom());
        m_type->setCurrentIndex(m_type->findData(static_cast<int>(c->getType())));
        m_couleur = c->getCouleur();
        majBoutonCouleur();
    }
    m_total->setText("-");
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
    if (idSelectionne() < 0) {
        QMessageBox::information(this, "Catégorie", "Sélectionnez d'abord une catégorie dans la liste.");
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
        QMessageBox::information(this, "Catégorie", "Sélectionnez d'abord une catégorie dans la liste.");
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
        QMessageBox::information(this, "Total", "Sélectionnez d'abord une catégorie dans la liste.");
        return;
    }
    if (m_debut->date() > m_fin->date()) {
        QMessageBox::warning(this, "Total", "La date de début doit précéder la date de fin.");
        return;
    }
    const double total = m_gestion->totalParCategorie(id, m_debut->date(), m_fin->date());
    m_total->setText(QLocale().toString(total, 'f', 0) + " F CFA");
}
