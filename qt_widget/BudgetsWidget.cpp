#include "BudgetsWidget.h"
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMap>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSet>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString montant(double v) { return QLocale().toString(v, 'f', 0) + " F CFA"; }
}

BudgetsWidget::BudgetsWidget(GestionnaireBudgets *budgets, GestionnaireCategories *categories,
                             QWidget *parent)
    : QWidget(parent), m_budgets(budgets), m_categories(categories)
{
    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"Nom", "Catégories", "Plafond", "Consommé", "Progression"});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->hide();

    m_nom = new QLineEdit(this);
    m_nom->setPlaceholderText("Ex. : Vie courante de décembre");
    m_plafond = new QDoubleSpinBox(this);
    m_plafond->setRange(0.0, 1e12);
    m_plafond->setDecimals(0);
    m_plafond->setSuffix(" F");
    m_plafond->setGroupSeparatorShown(true);

    const QDate aujourdhui = QDate::currentDate();
    m_mois = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), 1), this);
    m_mois->setCalendarPopup(true);
    m_mois->setDisplayFormat("MM/yyyy");

    auto *ligneMois = new QHBoxLayout;
    ligneMois->addWidget(new QLabel("Mois :", this));
    ligneMois->addWidget(m_mois);
    ligneMois->addStretch(1);

    m_listeCategories = new QListWidget(this);
    m_listeCategories->setMaximumHeight(110);

    auto *formulaire = new QFormLayout;
    formulaire->addRow("Nom", m_nom);
    formulaire->addRow("Plafond", m_plafond);
    formulaire->addRow("Catégories visées", m_listeCategories);

    auto *boutonCreer     = new QPushButton("Créer", this);
    auto *boutonModifier  = new QPushButton("Modifier", this);
    auto *boutonSupprimer = new QPushButton("Supprimer", this);
    auto *ligneBoutons = new QHBoxLayout;
    ligneBoutons->addWidget(boutonCreer);
    ligneBoutons->addWidget(boutonModifier);
    ligneBoutons->addWidget(boutonSupprimer);

    auto *principal = new QVBoxLayout(this);
    principal->addLayout(ligneMois);
    principal->addWidget(m_table, 1);
    principal->addLayout(formulaire);
    principal->addLayout(ligneBoutons);

    connect(boutonCreer,     &QPushButton::clicked, this, &BudgetsWidget::creer);
    connect(boutonModifier,  &QPushButton::clicked, this, &BudgetsWidget::modifier);
    connect(boutonSupprimer, &QPushButton::clicked, this, &BudgetsWidget::supprimer);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &BudgetsWidget::surSelection);
    connect(m_mois, &QDateEdit::dateChanged, this, &BudgetsWidget::rafraichir);

    rafraichirCategories();
    rafraichir();
}

int BudgetsWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

Budget BudgetsWidget::depuisFormulaire() const
{
    Budget b;
    b.setId(idSelectionne());
    b.setNom(m_nom->text().trimmed());
    b.setPlafond(m_plafond->value());
    QList<int> categorieIds;
    for (int i = 0; i < m_listeCategories->count(); ++i) {
        const QListWidgetItem *it = m_listeCategories->item(i);
        if (it->checkState() == Qt::Checked)
            categorieIds.append(it->data(Qt::UserRole).toInt());
    }
    b.setCategorieIds(categorieIds);
    return b;
}

// Seules les catégories de type Dépense peuvent être visées par un budget.
void BudgetsWidget::rafraichirCategories()
{
    const Budget courant = depuisFormulaire();
    QSet<int> cochees;
    for (int id : courant.getCategorieIds())
        cochees.insert(id);

    m_listeCategories->clear();
    for (const Categorie &c : m_categories->toutes()) {
        if (c.getType() != TypeTransaction::Depense)
            continue;
        auto *item = new QListWidgetItem(c.getNom(), m_listeCategories);
        item->setData(Qt::UserRole, c.getId());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(cochees.contains(c.getId()) ? Qt::Checked : Qt::Unchecked);
        item->setForeground(QColor(c.getCouleur()));
    }
    rafraichir();   // les noms de catégories affichés dans la table ont pu changer
}

void BudgetsWidget::rafraichir()
{
    QMap<int, QString> noms;
    for (const Categorie &c : m_categories->toutes())
        noms.insert(c.getId(), c.getNom());

    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Budget &b : m_budgets->tous()) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        QStringList nomsCategories;
        for (int id : b.getCategorieIds())
            nomsCategories << noms.value(id, "?");

        const double conso = m_budgets->consommation(b, m_mois->date().month(), m_mois->date().year());   // B4
        const bool depasse = conso > b.getPlafond();                                                     // B5
        const double pct   = b.getPlafond() > 0.0 ? conso / b.getPlafond() * 100.0 : 0.0;

        auto *itemNom = new QTableWidgetItem(b.getNom());
        itemNom->setData(Qt::UserRole, b.getId());
        auto *itemConso = new QTableWidgetItem(
            depasse ? QString("%1  (dépassé de %2)").arg(montant(conso), montant(conso - b.getPlafond()))
                    : montant(conso));
        if (depasse)
            itemConso->setForeground(QColor("#c0392b"));

        m_table->setItem(ligne, 0, itemNom);
        m_table->setItem(ligne, 1, new QTableWidgetItem(nomsCategories.join(", ")));
        m_table->setItem(ligne, 2, new QTableWidgetItem(montant(b.getPlafond())));
        m_table->setItem(ligne, 3, itemConso);

        auto *barre = new QProgressBar;
        barre->setRange(0, 100);
        barre->setValue(qMin(100, int(pct)));
        barre->setFormat(QString::number(int(pct)) + " %");
        barre->setStyleSheet(QString("QProgressBar::chunk { background: %1; }")
                                 .arg(depasse ? "#c0392b" : (pct >= 80 ? "#e67e22" : "#27ae60")));
        m_table->setCellWidget(ligne, 4, barre);
    }
    m_table->blockSignals(false);
}

void BudgetsWidget::surSelection()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    const auto b = m_budgets->trouver(id);
    if (!b)
        return;
    m_nom->setText(b->getNom());
    m_plafond->setValue(b->getPlafond());
    QSet<int> ids;
    for (int id : b->getCategorieIds())
        ids.insert(id);
    for (int i = 0; i < m_listeCategories->count(); ++i) {
        QListWidgetItem *it = m_listeCategories->item(i);
        it->setCheckState(ids.contains(it->data(Qt::UserRole).toInt()) ? Qt::Checked : Qt::Unchecked);
    }
}

void BudgetsWidget::creer()
{
    Budget b = depuisFormulaire();
    b.setId(-1);
    if (!m_budgets->creer(b)) {
        QMessageBox::warning(this, "Budget", m_budgets->derniereErreur());
        return;
    }
    m_nom->clear();
    rafraichir();
}

void BudgetsWidget::modifier()
{
    if (idSelectionne() < 0) {
        QMessageBox::information(this, "Budget", "Sélectionnez d'abord un budget dans la liste.");
        return;
    }
    if (!m_budgets->modifier(depuisFormulaire())) {
        QMessageBox::warning(this, "Budget", m_budgets->derniereErreur());
        return;
    }
    rafraichir();
}

void BudgetsWidget::supprimer()
{
    const int id = idSelectionne();
    if (id < 0) {
        QMessageBox::information(this, "Budget", "Sélectionnez d'abord un budget dans la liste.");
        return;
    }
    if (QMessageBox::question(this, "Supprimer", "Supprimer ce budget ?") != QMessageBox::Yes)
        return;
    if (!m_budgets->supprimer(id)) {
        QMessageBox::warning(this, "Budget", m_budgets->derniereErreur());
        return;
    }
    m_nom->clear();
    rafraichir();
}
