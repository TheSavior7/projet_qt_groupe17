#include "TransactionsWidget.h"
#include "DialogTransaction.h"
#include "EchangeCsv.h"
#include "Format.h"
#include "Theme.h"

#include <QAction>
#include <QButtonGroup>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QStandardPaths>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

// Valeurs de la liste des périodes
enum Periode { Tout, CeMois, MoisDernier, TroisMois, CetteAnnee, Personnalisee };

QDoubleSpinBox *champMontant(const QString &vide, QWidget *parent)
{
    auto *champ = new QDoubleSpinBox(parent);
    champ->setRange(0, 1000000000);
    champ->setDecimals(0);
    champ->setSingleStep(1000);
    champ->setGroupSeparatorShown(true);
    champ->setSpecialValueText(vide);   // affiché quand la valeur est 0 : pas de borne
    champ->setButtonSymbols(QAbstractSpinBox::NoButtons);
    champ->setFixedWidth(130);
    return champ;
}

} // namespace

TransactionsWidget::TransactionsWidget(GestionnaireTransaction *transactions, GestionCompte *comptes,
                                       GestionnaireCategories *categories, QWidget *parent)
    : QWidget(parent)
    , m_transactions(transactions)
    , m_comptes(comptes)
    , m_categories(categories)
{
    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(36, 32, 36, 28);
    page->setSpacing(20);

    m_boutonNouveau = new QPushButton("Nouvelle transaction", this);
    m_boutonNouveau->setProperty("role", "primaire");
    m_boutonNouveau->setIcon(Theme::icone("plus", Theme::couleurs().fond));
    m_boutonNouveau->setIconSize(QSize(16, 16));
    m_boutonNouveau->setCursor(Qt::PointingHandCursor);
    m_boutonNouveau->setShortcut(QKeySequence("Ctrl+N"));
    connect(m_boutonNouveau, &QPushButton::clicked, this, &TransactionsWidget::nouvelleTransaction);
    page->addWidget(Theme::enTete("Transactions",
                                  "Chaque entrée et chaque sortie d'argent, de la plus récente à la plus ancienne.",
                                  m_boutonNouveau, this));

    // Les filtres déclenchent une relecture 200 ms après la dernière frappe
    m_attente = new QTimer(this);
    m_attente->setSingleShot(true);
    m_attente->setInterval(200);
    connect(m_attente, &QTimer::timeout, this, &TransactionsWidget::rafraichir);

    page->addWidget(construireFiltres());

    // Ligne au-dessus du tableau : le nombre de résultats et les actions sur la sélection
    auto *barre = new QHBoxLayout;
    m_compteur = Theme::texte("", "etiquette", this);
    m_boutonModifier = new QPushButton("Modifier", this);
    m_boutonSupprimer = new QPushButton("Supprimer", this);
    m_boutonSupprimer->setProperty("role", "danger");
    for (QPushButton *bouton : { m_boutonModifier, m_boutonSupprimer })
        bouton->setCursor(Qt::PointingHandCursor);
    connect(m_boutonModifier, &QPushButton::clicked, this, &TransactionsWidget::modifier);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &TransactionsWidget::supprimer);
    m_boutonExporter = new QPushButton(Theme::icone("exporter", Theme::couleurs().encre), "Exporter", this);
    m_boutonExporter->setToolTip("Enregistre la liste affichée dans un fichier CSV (Excel, LibreOffice)");
    m_boutonImporter = new QPushButton(Theme::icone("importer", Theme::couleurs().encre), "Importer", this);
    m_boutonImporter->setToolTip("Ajoute les transactions d'un fichier CSV");
    for (QPushButton *bouton : { m_boutonExporter, m_boutonImporter }) {
        bouton->setIconSize(QSize(16, 16));
        bouton->setCursor(Qt::PointingHandCursor);
    }
    connect(m_boutonExporter, &QPushButton::clicked, this, &TransactionsWidget::exporterCsv);
    connect(m_boutonImporter, &QPushButton::clicked, this, &TransactionsWidget::importerCsv);
    barre->addWidget(m_compteur, 1);
    barre->addWidget(m_boutonExporter);
    barre->addWidget(m_boutonImporter);
    barre->addSpacing(12);
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);
    page->addLayout(barre);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({ "Date", "Description", "Catégorie", "Compte", "Montant" });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setFocusPolicy(Qt::StrongFocus);
    m_table->setIconSize(QSize(12, 12));
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(46);
    QHeaderView *entetes = m_table->horizontalHeader();
    entetes->setHighlightSections(false);
    entetes->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    entetes->setSectionResizeMode(QHeaderView::Fixed);
    entetes->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 130);
    m_table->setColumnWidth(2, 180);
    m_table->setColumnWidth(3, 170);
    m_table->setColumnWidth(4, 170);
    m_table->horizontalHeaderItem(4)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &TransactionsWidget::surSelection);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &TransactionsWidget::modifier);
    auto *toucheSupprimer = new QShortcut(QKeySequence::Delete, m_table);
    toucheSupprimer->setContext(Qt::WidgetShortcut);
    connect(toucheSupprimer, &QShortcut::activated, this, &TransactionsWidget::supprimer);
    page->addWidget(m_table, 1);

    m_vide = Theme::texte("", "vide", this);
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setWordWrap(true);
    page->addWidget(m_vide, 1);

    // Pied : les totaux de ce qui est affiché
    auto *pied = new QHBoxLayout;
    pied->setSpacing(28);
    m_totalRevenus = Theme::texte("", "positif", this);
    m_totalDepenses = Theme::texte("", "etiquette", this);
    m_totalSolde = Theme::texte("", "section", this);
    pied->addWidget(m_totalRevenus);
    pied->addWidget(m_totalDepenses);
    pied->addStretch(1);
    pied->addWidget(m_totalSolde);
    page->addLayout(pied);

    rafraichirListes();
    rafraichir();
}

QWidget *TransactionsWidget::construireFiltres()
{
    auto *carte = new QFrame(this);
    carte->setProperty("role", "carte");
    auto *lignes = new QVBoxLayout(carte);
    lignes->setContentsMargins(18, 16, 18, 16);
    lignes->setSpacing(12);

    m_recherche = new QLineEdit(carte);
    m_recherche->setPlaceholderText("Rechercher dans les descriptions");
    m_recherche->setClearButtonEnabled(true);
    m_recherche->addAction(Theme::icone("recherche", Theme::couleurs().gris), QLineEdit::LeadingPosition);
    connect(m_recherche, &QLineEdit::textChanged, this, [this]() { m_attente->start(); });

    // Contrôle segmenté : tous, revenus ou dépenses
    auto *segments = new QHBoxLayout;
    segments->setSpacing(0);
    m_groupeType = new QButtonGroup(this);
    const QStringList libelles = { "Tous", "Revenus", "Dépenses" };
    for (int i = 0; i < libelles.size(); i++) {
        auto *bouton = new QPushButton(libelles[i], carte);
        bouton->setProperty("role", "segment");
        if (i == 0)
            bouton->setProperty("position", "debut");
        if (i == libelles.size() - 1)
            bouton->setProperty("position", "fin");
        bouton->setCheckable(true);
        bouton->setCursor(Qt::PointingHandCursor);
        bouton->setMinimumWidth(i == 0 ? 64 : 96);
        m_groupeType->addButton(bouton, i);
        segments->addWidget(bouton);
    }
    m_groupeType->button(0)->setChecked(true);
    connect(m_groupeType, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this]() { m_attente->start(); });

    m_periode = new QComboBox(carte);
    m_periode->setMinimumWidth(190);
    m_periode->addItems({ "Toutes les dates", "Ce mois", "Mois dernier", "Trois derniers mois",
                          "Cette année", "Période personnalisée" });
    connect(m_periode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsWidget::surPeriode);

    m_compte = new QComboBox(carte);
    m_categorie = new QComboBox(carte);
    m_categorie->setIconSize(QSize(12, 12));
    m_compte->setMinimumWidth(160);
    m_categorie->setMinimumWidth(190);
    connect(m_compte, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { m_attente->start(); });
    connect(m_categorie, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { m_attente->start(); });

    m_min = champMontant("Montant min.", carte);
    m_max = champMontant("Montant max.", carte);
    connect(m_min, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { m_attente->start(); });
    connect(m_max, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { m_attente->start(); });

    // Dates de la période personnalisée, cachées le reste du temps
    m_dates = new QWidget(carte);
    auto *ligneDates = new QHBoxLayout(m_dates);
    ligneDates->setContentsMargins(0, 0, 0, 0);
    ligneDates->setSpacing(8);
    m_debut = new QDateEdit(QDate::currentDate().addMonths(-1), m_dates);
    m_fin = new QDateEdit(QDate::currentDate(), m_dates);
    for (QDateEdit *champ : { m_debut, m_fin }) {
        champ->setCalendarPopup(true);
        champ->setDisplayFormat("dd/MM/yyyy");
        connect(champ, &QDateEdit::dateChanged, this, [this]() { m_attente->start(); });
    }
    ligneDates->addWidget(Theme::texte("Du", "etiquette", m_dates));
    ligneDates->addWidget(m_debut);
    ligneDates->addWidget(Theme::texte("au", "etiquette", m_dates));
    ligneDates->addWidget(m_fin);
    ligneDates->addStretch(1);
    m_dates->hide();

    m_boutonEffacer = new QPushButton("Effacer les filtres", carte);
    m_boutonEffacer->setProperty("role", "discret");
    m_boutonEffacer->setCursor(Qt::PointingHandCursor);
    m_boutonEffacer->setIcon(Theme::icone("fermer", Theme::couleurs().gris));
    connect(m_boutonEffacer, &QPushButton::clicked, this, &TransactionsWidget::effacerFiltres);

    // Première ligne : texte, type et période. Deuxième : compte, catégorie, montants.
    // Les dates de la période personnalisée ont leur propre ligne, visible seulement si besoin.
    auto *ligne1 = new QHBoxLayout;
    ligne1->setSpacing(12);
    ligne1->addWidget(m_recherche, 1);
    ligne1->addLayout(segments);
    ligne1->addWidget(m_periode);
    auto *ligne2 = new QHBoxLayout;
    ligne2->setSpacing(12);
    ligne2->addWidget(m_compte, 1);
    ligne2->addWidget(m_categorie, 1);
    ligne2->addWidget(m_min);
    ligne2->addWidget(m_max);
    ligne2->addStretch(1);
    ligne2->addWidget(m_boutonEffacer);
    lignes->addLayout(ligne1);
    lignes->addLayout(ligne2);
    lignes->addWidget(m_dates);
    return carte;
}

void TransactionsWidget::rafraichirListes()
{
    const int compteChoisi = m_compte->currentData().toInt();
    const int categorieChoisie = m_categorie->currentData().toInt();

    m_nomsComptes.clear();
    m_compte->blockSignals(true);
    m_compte->clear();
    m_compte->addItem("Tous les comptes", -1);
    // Les comptes archivés restent dans le filtre : leur historique se consulte toujours
    for (const Compte &c : m_comptes->consulterComptes()) {
        m_nomsComptes.insert(c.getId(), c.getNom());
        m_compte->addItem(c.estArchive() ? c.getNom() + " (archivé)" : c.getNom(), c.getId());
    }
    m_compte->setCurrentIndex(qMax(0, m_compte->findData(compteChoisi)));
    m_compte->blockSignals(false);

    m_listeCategories.clear();
    m_categorie->blockSignals(true);
    m_categorie->clear();
    m_categorie->addItem("Toutes les catégories", -1);
    for (const Categorie &c : m_categories->toutes()) {
        m_listeCategories.insert(c.getId(), c);
        m_categorie->addItem(Theme::pastille(QColor(c.getCouleur())), c.getNom(), c.getId());
    }
    m_categorie->setCurrentIndex(qMax(0, m_categorie->findData(categorieChoisie)));
    m_categorie->blockSignals(false);

    // Sans compte, une transaction n'a nulle part où aller
    const bool aDesComptes = !m_comptes->comptesActifs().isEmpty();
    m_boutonNouveau->setEnabled(aDesComptes);
    m_boutonNouveau->setToolTip(aDesComptes ? "Ctrl+N" : "Créez d'abord un compte");
}

FiltreTransaction TransactionsWidget::filtreCourant() const
{
    FiltreTransaction filtre;
    filtre.texte = m_recherche->text().trimmed();
    filtre.compteId = m_compte->currentData().toInt();
    filtre.categorieId = m_categorie->currentData().toInt();

    const int type = m_groupeType->checkedId();
    if (type == 1)
        filtre.type = static_cast<int>(TypeTransaction::Revenu);
    else if (type == 2)
        filtre.type = static_cast<int>(TypeTransaction::Depense);

    const QDate aujourdhui = QDate::currentDate();
    const QDate debutDuMois(aujourdhui.year(), aujourdhui.month(), 1);
    switch (m_periode->currentIndex()) {
    case CeMois:
        filtre.dateDebut = debutDuMois;
        filtre.dateFin = debutDuMois.addMonths(1).addDays(-1);
        break;
    case MoisDernier:
        filtre.dateDebut = debutDuMois.addMonths(-1);
        filtre.dateFin = debutDuMois.addDays(-1);
        break;
    case TroisMois:
        filtre.dateDebut = debutDuMois.addMonths(-2);
        filtre.dateFin = debutDuMois.addMonths(1).addDays(-1);
        break;
    case CetteAnnee:
        filtre.dateDebut = QDate(aujourdhui.year(), 1, 1);
        filtre.dateFin = QDate(aujourdhui.year(), 12, 31);
        break;
    case Personnalisee:
        filtre.dateDebut = m_debut->date();
        filtre.dateFin = m_fin->date();
        break;
    default:
        break;
    }

    if (m_min->value() > 0)
        filtre.montantMin = m_min->value();
    if (m_max->value() > 0)
        filtre.montantMax = m_max->value();
    return filtre;
}

void TransactionsWidget::rafraichir()
{
    const int idAvant = idSelectionne();
    const FiltreTransaction filtre = filtreCourant();
    const QList<Transaction> liste = m_transactions->rechercher(filtre);
    const Couleurs &couleurs = Theme::couleurs();

    m_table->setRowCount(0);
    double revenus = 0;
    double depenses = 0;
    for (const Transaction &t : liste) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        auto *date = new QTableWidgetItem(Format::date(t.getDate()));
        date->setData(Qt::UserRole, t.getId());
        date->setForeground(couleurs.gris);
        m_table->setItem(ligne, 0, date);

        const QString texte = t.getDescription().isEmpty() ? "Sans description" : t.getDescription();
        auto *description = new QTableWidgetItem(texte);
        if (t.getDescription().isEmpty())
            description->setForeground(couleurs.gris);
        m_table->setItem(ligne, 1, description);

        const Categorie categorie = m_listeCategories.value(t.getCategorieId());
        auto *celluleCategorie = new QTableWidgetItem(Theme::pastille(QColor(categorie.getCouleur())),
                                                      categorie.getNom());
        m_table->setItem(ligne, 2, celluleCategorie);

        auto *compte = new QTableWidgetItem(m_nomsComptes.value(t.getCompteId()));
        compte->setForeground(couleurs.gris);
        m_table->setItem(ligne, 3, compte);

        auto *montant = new QTableWidgetItem(Format::montantSigne(t.getMontant(), t.getType()));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont police("Outfit Medium");
        police.setPixelSize(14);
        montant->setFont(police);
        // Les virements s'affichent mais ne comptent pas dans les totaux : l'argent ne fait que changer de compte
        if (t.getType() == TypeTransaction::Revenu) {
            montant->setForeground(couleurs.vert);
            if (!t.estVirement())
                revenus += t.getMontant();
        } else if (!t.estVirement()) {
            depenses += t.getMontant();
        }
        if (t.estVirement())
            description->setToolTip("Virement entre comptes : ni revenu ni dépense");
        m_table->setItem(ligne, 4, montant);

        if (t.getId() == idAvant)
            m_table->selectRow(ligne);
    }

    // État vide : on dit pourquoi la liste est vide et quoi faire
    const bool vide = liste.isEmpty();
    m_table->setVisible(!vide);
    m_vide->setVisible(vide);
    const bool filtreActif = !filtre.texte.isEmpty() || filtre.compteId > 0 || filtre.categorieId > 0
                             || filtre.type >= 0 || filtre.dateDebut.isValid()
                             || filtre.montantMin >= 0 || filtre.montantMax >= 0;
    if (filtreActif)
        m_vide->setText("Aucune transaction ne correspond à ces filtres.\nEssayez d'en retirer un.");
    else if (m_nomsComptes.isEmpty())
        m_vide->setText("Pas encore de transaction.\nCommencez par créer un compte dans l'écran Comptes.");
    else
        m_vide->setText("Pas encore de transaction.\nAjoutez la première avec le bouton Nouvelle transaction.");
    m_boutonEffacer->setEnabled(filtreActif);

    const int n = liste.size();
    m_compteur->setText(n == 1 ? "1 transaction" : QString("%1 transactions").arg(n));
    m_boutonExporter->setEnabled(n > 0);
    m_totalRevenus->setText("Revenus  " + Format::montantSigne(revenus, TypeTransaction::Revenu));
    m_totalDepenses->setText("Dépenses  " + Format::montantSigne(depenses, TypeTransaction::Depense));
    const double solde = revenus - depenses;
    m_totalSolde->setText("Solde  " + Format::montantSigne(solde, solde >= 0 ? TypeTransaction::Revenu
                                                                              : TypeTransaction::Depense));
    surSelection();
}

void TransactionsWidget::surPeriode()
{
    m_dates->setVisible(m_periode->currentIndex() == Personnalisee);
    m_attente->start();
}

void TransactionsWidget::effacerFiltres()
{
    // Les signaux sont coupés pour ne relire la liste qu'une fois à la fin
    for (QWidget *champ : std::initializer_list<QWidget *>{ m_recherche, m_compte, m_categorie, m_periode, m_min, m_max })
        champ->blockSignals(true);
    m_recherche->clear();
    m_compte->setCurrentIndex(0);
    m_categorie->setCurrentIndex(0);
    m_periode->setCurrentIndex(Tout);
    m_min->setValue(0);
    m_max->setValue(0);
    for (QWidget *champ : std::initializer_list<QWidget *>{ m_recherche, m_compte, m_categorie, m_periode, m_min, m_max })
        champ->blockSignals(false);
    m_groupeType->button(0)->setChecked(true);
    m_dates->hide();
    rafraichir();
}

int TransactionsWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || !m_table->item(ligne, 0) || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

void TransactionsWidget::surSelection()
{
    const bool choisie = idSelectionne() > 0;
    m_boutonModifier->setEnabled(choisie);
    m_boutonSupprimer->setEnabled(choisie);
    const QString aide = choisie ? QString() : "Sélectionnez une transaction";
    m_boutonModifier->setToolTip(aide);
    m_boutonSupprimer->setToolTip(aide);
}

namespace {

// Remet en base une transaction supprimée (les deux moitiés pour un virement) et rend son nouvel identifiant
int recreer(GestionnaireTransaction *gestion, const Transaction &t, const std::optional<Transaction> &autreMoitie)
{
    bool ok = false;
    if (t.estVirement() && autreMoitie) {
        const bool emise = t.getType() == TypeTransaction::Depense;
        const Transaction &sortie = emise ? t : *autreMoitie;
        const Transaction &entree = emise ? *autreMoitie : t;
        ok = gestion->enregistrerVirement(sortie.getCompteId(), entree.getCompteId(), sortie.getMontant(),
                                          sortie.getDate(), sortie.getDescription(),
                                          sortie.getCategorieId(), entree.getCategorieId());
    } else {
        Transaction copie(t.getCompteId(), t.getCategorieId(), t.getMontant(), t.getDate(),
                          t.getDescription(), t.getType());
        ok = gestion->enregistrerTransaction(copie);
    }
    return ok ? gestion->dernierId() : -1;
}

QString nomCourt(const Transaction &t)
{
    return t.getDescription().isEmpty() ? QString("la transaction") : t.getDescription();
}

} // namespace

void TransactionsWidget::nouvelleTransaction()
{
    if (m_comptes->comptesActifs().isEmpty())
        return;
    DialogTransaction dialogue(m_transactions, m_comptes, m_categories, this);
    // Si la liste est filtrée sur un compte, on le propose d'office
    if (m_compte->currentData().toInt() > 0)
        dialogue.choisirCompte(m_compte->currentData().toInt());
    if (dialogue.exec() != QDialog::Accepted)
        return;
    if (m_historique) {
        const int id = m_transactions->dernierId();
        const std::optional<Transaction> creee = m_transactions->trouver(id);
        if (creee) {
            HistoriqueTransactions *h = m_historique;
            GestionnaireTransaction *g = m_transactions;
            const HistoriqueTransactions::Identite identite = h->identite(id);
            const Transaction copie = *creee;
            h->enregistrer({ "Ajout de " + nomCourt(copie),
                             [g, identite]() { return g->supprimerTransaction(*identite); },
                             [g, h, identite, copie]() {
                                 const int nouvel = recreer(g, copie, std::nullopt);
                                 if (nouvel > 0)
                                     h->renommer(identite, nouvel);
                                 return nouvel > 0;
                             } });
        }
    }
    rafraichir();
    emit donneesModifiees();
    emit message("Transaction enregistrée");
}

void TransactionsWidget::modifier()
{
    const int id = idSelectionne();
    if (id <= 0)
        return;
    const std::optional<Transaction> t = m_transactions->trouver(id);
    if (!t)
        return;
    if (t->estVirement()) {
        QMessageBox::information(this, "Virement",
                                 "Un virement se compose de deux transactions liées, une sur chaque compte. "
                                 "Pour le corriger, supprimez-le puis refaites-le depuis l'écran Comptes.");
        return;
    }

    DialogTransaction dialogue(m_transactions, m_comptes, m_categories, this);
    dialogue.modifier(*t);
    if (dialogue.exec() != QDialog::Accepted)
        return;
    if (m_historique) {
        const std::optional<Transaction> apres = m_transactions->trouver(id);
        if (apres) {
            GestionnaireTransaction *g = m_transactions;
            const HistoriqueTransactions::Identite identite = m_historique->identite(id);
            const Transaction avant = *t;
            const Transaction nouvelle = *apres;
            auto appliquer = [g, identite](Transaction version) {
                version.setId(*identite);
                return g->modifierTransaction(version);
            };
            m_historique->enregistrer({ "Modification de " + nomCourt(avant),
                                        [appliquer, avant]() { return appliquer(avant); },
                                        [appliquer, nouvelle]() { return appliquer(nouvelle); } });
        }
    }
    rafraichir();
    emit donneesModifiees();
    emit message("Transaction modifiée");
}

void TransactionsWidget::supprimer()
{
    const int id = idSelectionne();
    if (id <= 0)
        return;
    const std::optional<Transaction> t = m_transactions->trouver(id);
    if (!t)
        return;

    QMessageBox boite(this);
    boite.setIcon(QMessageBox::Question);
    boite.setWindowTitle("Supprimer la transaction");
    boite.setText("Supprimer cette transaction ?");
    if (t->estVirement())
        boite.setInformativeText(QString("Virement de %1 du %2. Les deux moitiés, sur les deux comptes, "
                                         "seront supprimées.")
                                     .arg(Format::montant(t->getMontant()), Format::date(t->getDate())));
    else
        boite.setInformativeText(QString("%1 du %2. Le solde du compte sera recalculé.")
                                     .arg(Format::montantSigne(t->getMontant(), t->getType()),
                                          Format::date(t->getDate())));
    QPushButton *oui = boite.addButton("Supprimer", QMessageBox::DestructiveRole);
    oui->setProperty("role", "danger");
    QPushButton *non = boite.addButton("Annuler", QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();
    if (boite.clickedButton() != oui)
        return;

    // On garde de quoi la recréer : le bouton Annuler du message la remet en place
    const std::optional<Transaction> autreMoitie = t->estVirement() ? m_transactions->trouver(t->getLienId())
                                                                     : std::nullopt;
    if (!m_transactions->supprimerTransaction(id)) {
        QMessageBox::warning(this, "Suppression impossible", m_transactions->derniereErreur());
        return;
    }
    rafraichir();
    emit donneesModifiees();

    const Transaction supprimee = *t;
    if (!m_historique) {
        emit message(supprimee.estVirement() ? "Virement supprimé" : "Transaction supprimée");
        return;
    }
    GestionnaireTransaction *g = m_transactions;
    HistoriqueTransactions *h = m_historique;
    const HistoriqueTransactions::Identite identite = h->identite(id);
    h->enregistrer({ "Suppression de " + nomCourt(supprimee),
                     [g, h, identite, supprimee, autreMoitie]() {
                         const int nouvel = recreer(g, supprimee, autreMoitie);
                         if (nouvel > 0)
                             h->renommer(identite, nouvel);
                         return nouvel > 0;
                     },
                     [g, identite]() { return g->supprimerTransaction(*identite); } });
    emit messageAnnulable(supprimee.estVirement() ? "Virement supprimé" : "Transaction supprimée",
                          [h]() { h->annuler(); });
}

void TransactionsWidget::filtrerSurCompte(int compteId)
{
    effacerFiltres();
    const int index = m_compte->findData(compteId);
    if (index >= 0)
        m_compte->setCurrentIndex(index);
    rafraichir();
}

void TransactionsWidget::exporterCsv()
{
    const QList<Transaction> liste = m_transactions->rechercher(filtreCourant());
    if (liste.isEmpty())
        return;
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString nom = QString("Cashflood-transactions-%1.csv").arg(QDate::currentDate().toString(Qt::ISODate));
    const QString chemin = QFileDialog::getSaveFileName(this, "Exporter les transactions affichées",
                                                        QDir(dossier).filePath(nom), "Fichier CSV (*.csv)");
    if (chemin.isEmpty())
        return;

    EchangeCsv echange(m_transactions, m_comptes, m_categories);
    if (!echange.exporter(liste, chemin)) {
        QMessageBox::warning(this, "Export impossible", echange.derniereErreur());
        return;
    }
    emit message(QString("%1 transaction%2 exportée%2").arg(liste.size()).arg(liste.size() > 1 ? "s" : ""));
}

void TransactionsWidget::importerCsv()
{
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString chemin = QFileDialog::getOpenFileName(this, "Importer des transactions", dossier,
                                                        "Fichier CSV (*.csv)");
    if (chemin.isEmpty())
        return;

    EchangeCsv echange(m_transactions, m_comptes, m_categories);
    const BilanImport bilan = echange.importer(chemin);

    // Le compte rendu dit tout ce qui a été fait et pourquoi une ligne a été laissée
    QString resume = QString("%1 transaction%2 importée%2.").arg(bilan.importees).arg(bilan.importees > 1 ? "s" : "");
    if (bilan.doublons > 0)
        resume += QString("\n%1 déjà présente%2, laissée%2 de côté.").arg(bilan.doublons).arg(bilan.doublons > 1 ? "s" : "");
    if (bilan.categoriesCreees > 0)
        resume += QString("\n%1 catégorie%2 créée%2.").arg(bilan.categoriesCreees).arg(bilan.categoriesCreees > 1 ? "s" : "");
    QMessageBox boite(this);
    boite.setWindowTitle("Import terminé");
    boite.setIcon(bilan.rejets.isEmpty() ? QMessageBox::Information : QMessageBox::Warning);
    boite.setText(resume);
    if (!bilan.rejets.isEmpty()) {
        boite.setInformativeText(QString("%1 ligne%2 refusée%2, détail ci-dessous.")
                                     .arg(bilan.rejets.size()).arg(bilan.rejets.size() > 1 ? "s" : ""));
        boite.setDetailedText(bilan.rejets.join("\n"));
    }
    boite.exec();

    if (bilan.importees > 0 || bilan.categoriesCreees > 0) {
        rafraichirListes();
        rafraichir();
        emit donneesModifiees();
    }
}
