#include "BudgetsWidget.h"
#include "Format.h"
#include "Theme.h"
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSet>
#include <QTableWidget>
#include <QVBoxLayout>

BudgetsWidget::BudgetsWidget(GestionnaireBudgets *budgets, GestionnaireCategories *categories,
                             QWidget *parent)
    : QWidget(parent), m_budgets(budgets), m_categories(categories)
{
    m_table = new QTableWidget(0, 4, this);
    m_table->setHorizontalHeaderLabels({"Budget", "Plafond", "Consommé", "Progression"});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(62);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setColumnWidth(1, 120);
    m_table->setColumnWidth(2, 120);
    m_table->setColumnWidth(3, 150);

    // Message posé dans la zone de la table tant qu'aucun budget n'existe pour ce mois
    m_vide = Theme::texte("Aucun budget pour l'instant.\n"
                          "Donnez-lui un nom, un plafond et ses catégories dans le formulaire.",
                          "vide", m_table->viewport());
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setWordWrap(true);
    auto *zoneVide = new QVBoxLayout(m_table->viewport());
    zoneVide->addWidget(m_vide);

    // Le mois étudié, à droite du titre (B4 et B5 se lisent mois par mois)
    const QDate aujourdhui = QDate::currentDate();
    m_mois = new QDateEdit(QDate(aujourdhui.year(), aujourdhui.month(), 1), this);
    m_mois->setCalendarPopup(true);
    m_mois->setDisplayFormat("MMMM yyyy");
    m_mois->setMinimumWidth(170);
    auto *choixMois = new QWidget(this);
    auto *ligneMois = new QHBoxLayout(choixMois);
    ligneMois->setContentsMargins(0, 0, 0, 0);
    ligneMois->setSpacing(10);
    ligneMois->addWidget(Theme::texte("Mois", "etiquette", choixMois));
    ligneMois->addWidget(m_mois);

    // Formulaire (B1, B2)
    auto *carte = new QFrame(this);
    carte->setProperty("role", "carte");
    carte->setFixedWidth(340);
    m_titreFormulaire = Theme::texte("Nouveau budget", "section", carte);

    m_nom = new QLineEdit(carte);
    m_nom->setPlaceholderText("Ex. : Vie courante");
    m_nom->setMaxLength(40);
    m_plafond = new QDoubleSpinBox(carte);
    m_plafond->setRange(0.0, 1e12);
    m_plafond->setDecimals(0);
    m_plafond->setSingleStep(5000);
    m_plafond->setSuffix(" F CFA");
    m_plafond->setGroupSeparatorShown(true);

    m_listeCategories = new QListWidget(carte);
    m_listeCategories->setIconSize(QSize(12, 12));
    m_listeCategories->setMinimumHeight(170);

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(14);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Nom", carte), m_nom);
    formulaire->addRow(Theme::etiquetteChamp("Plafond", carte), m_plafond);

    auto *boutonCreer = new QPushButton("Créer", carte);
    boutonCreer->setProperty("role", "primaire");
    m_boutonModifier  = new QPushButton("Modifier", carte);
    m_boutonSupprimer = new QPushButton("Supprimer", carte);
    m_boutonSupprimer->setProperty("role", "danger");
    auto *ligneBoutons = new QHBoxLayout;
    ligneBoutons->setSpacing(8);
    for (QPushButton *bouton : {boutonCreer, m_boutonModifier, m_boutonSupprimer}) {
        bouton->setCursor(Qt::PointingHandCursor);
        ligneBoutons->addWidget(bouton);
    }

    auto *blocFormulaire = new QVBoxLayout(carte);
    blocFormulaire->setContentsMargins(22, 20, 22, 20);
    blocFormulaire->setSpacing(14);
    blocFormulaire->addWidget(m_titreFormulaire);
    blocFormulaire->addLayout(formulaire);
    blocFormulaire->addWidget(Theme::texte("Catégories visées", "etiquette", carte));
    blocFormulaire->addWidget(m_listeCategories, 1);
    blocFormulaire->addLayout(ligneBoutons);

    auto *corps = new QHBoxLayout;
    corps->setSpacing(20);
    corps->addWidget(m_table, 1);
    auto *colonneDroite = new QVBoxLayout;
    colonneDroite->addWidget(carte);
    colonneDroite->addStretch(1);
    corps->addLayout(colonneDroite);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(36, 32, 36, 28);
    principal->setSpacing(20);
    principal->addWidget(Theme::enTete("Budgets",
                                       "Un plafond par mois pour une ou plusieurs catégories de dépenses. "
                                       "La barre passe à l'orange à 80 %, au rouge au-delà du plafond.",
                                       choixMois, this));
    principal->addLayout(corps, 1);

    connect(boutonCreer,       &QPushButton::clicked, this, &BudgetsWidget::creer);
    connect(m_boutonModifier,  &QPushButton::clicked, this, &BudgetsWidget::modifier);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &BudgetsWidget::supprimer);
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

void BudgetsWidget::majBoutons()
{
    const bool choisi = idSelectionne() > 0;
    m_boutonModifier->setEnabled(choisi);
    m_boutonSupprimer->setEnabled(choisi);
    m_titreFormulaire->setText(choisi ? "Modifier le budget" : "Nouveau budget");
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
    for (const Categorie &c : m_categories->saisissables()) {
        if (c.getType() != TypeTransaction::Depense)
            continue;
        auto *item = new QListWidgetItem(Theme::pastille(QColor(c.getCouleur())), c.getNom(), m_listeCategories);
        item->setData(Qt::UserRole, c.getId());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(cochees.contains(c.getId()) ? Qt::Checked : Qt::Unchecked);
    }
    rafraichir();   // les noms de catégories affichés dans la table ont pu changer
}

void BudgetsWidget::rafraichir()
{
    const Couleurs &couleurs = Theme::couleurs();
    QMap<int, QString> noms;
    for (const Categorie &c : m_categories->toutes())
        noms.insert(c.getId(), c.getNom());

    const int conserve = idSelectionne();
    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Budget &b : m_budgets->tous()) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        QStringList nomsCategories;
        for (int id : b.getCategorieIds())
            nomsCategories << noms.value(id, "?");

        const QDate mois = m_mois->date();
        const double conso = m_budgets->consommation(b, mois.month(), mois.year());   // B4
        const bool depasse = m_budgets->plafondDepasse(b, mois.month(), mois.year()); // B5
        const double pct   = m_budgets->pourcentage(b, mois.month(), mois.year());

        // Nom du budget et, dessous, les catégories qu'il surveille
        auto *itemNom = new QTableWidgetItem;
        itemNom->setData(Qt::UserRole, b.getId());
        itemNom->setToolTip(nomsCategories.join("\n"));
        auto *celluleNom = new QWidget;
        celluleNom->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *blocNom = new QVBoxLayout(celluleNom);
        blocNom->setContentsMargins(12, 0, 8, 0);
        blocNom->setSpacing(2);
        blocNom->addStretch(1);
        blocNom->addWidget(Theme::texte(b.getNom(), "etiquetteForte", celluleNom));
        QLabel *categories = Theme::texte(nomsCategories.join(", "), "etiquette", celluleNom);
        categories->setMinimumWidth(10);
        blocNom->addWidget(categories);
        blocNom->addStretch(1);
        auto *itemConso = new QTableWidgetItem(Format::montant(conso));
        if (depasse) {
            itemConso->setForeground(couleurs.rouge);
            itemConso->setToolTip("Plafond dépassé de " + Format::montant(conso - b.getPlafond()));
        }

        m_table->setItem(ligne, 0, itemNom);
        m_table->setCellWidget(ligne, 0, celluleNom);
        m_table->setItem(ligne, 1, new QTableWidgetItem(Format::montant(b.getPlafond())));
        m_table->setItem(ligne, 2, itemConso);

        // La couleur de la barre vient de la feuille de style, selon la propriété etat
        auto *cellule = new QWidget;
        auto *ligneBarre = new QHBoxLayout(cellule);
        ligneBarre->setContentsMargins(10, 0, 12, 0);
        ligneBarre->setSpacing(10);
        auto *barre = new QProgressBar(cellule);
        barre->setRange(0, 100);
        barre->setValue(qMin(100, int(pct)));
        barre->setTextVisible(false);
        barre->setMinimumWidth(40);
        barre->setProperty("etat", depasse ? "depasse" : (pct >= 80 ? "proche" : "normal"));
        auto *texte = Theme::texte(QString::number(int(pct)) + " %", depasse ? "alerte" : "etiquette", cellule);
        texte->setMinimumWidth(40);
        texte->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        ligneBarre->addWidget(barre, 1);
        ligneBarre->addWidget(texte);
        cellule->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_table->setCellWidget(ligne, 3, cellule);

        if (b.getId() == conserve)
            m_table->selectRow(ligne);
    }
    m_table->blockSignals(false);
    m_vide->setVisible(m_table->rowCount() == 0);
    majBoutons();
}

void BudgetsWidget::surSelection()
{
    majBoutons();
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
    emit donneesModifiees();
}

void BudgetsWidget::modifier()
{
    if (idSelectionne() < 0)
        return;
    if (!m_budgets->modifier(depuisFormulaire())) {
        QMessageBox::warning(this, "Budget", m_budgets->derniereErreur());
        return;
    }
    rafraichir();
    emit donneesModifiees();
}

void BudgetsWidget::supprimer()
{
    const int id = idSelectionne();
    if (id < 0)
        return;
    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Question);
    boite.setWindowTitle("Supprimer le budget");
    boite.setText(QString("Supprimer le budget %1 ?").arg(m_nom->text()));
    boite.setInformativeText("Les transactions et les catégories ne sont pas touchées.");
    QPushButton *oui = boite.addButton("Supprimer", QMessageBox::DestructiveRole);
    oui->setProperty("role", "danger");
    QPushButton *non = boite.addButton("Annuler", QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();
    if (boite.clickedButton() != oui)
        return;

    if (!m_budgets->supprimer(id)) {
        QMessageBox::warning(this, "Budget", m_budgets->derniereErreur());
        return;
    }
    m_nom->clear();
    rafraichir();
    emit donneesModifiees();
}
