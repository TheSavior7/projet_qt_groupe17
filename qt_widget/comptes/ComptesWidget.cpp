#include "ComptesWidget.h"
#include "DialogAjouterCompte.h"
#include "DialogVirement.h"
#include "Format.h"
#include "Theme.h"
#include <QCheckBox>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSize>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QPushButton *boutonSecondaire(const QString &texte, const QString &icone,
                              const QColor &couleur, QWidget *parent)
{
    auto *bouton = new QPushButton(Theme::icone(icone, couleur), texte, parent);
    bouton->setIconSize(QSize(16, 16));
    return bouton;
}

} // namespace

ComptesWidget::ComptesWidget(GestionCompte *comptes, GestionnaireTransaction *transactions,
                             GestionnaireCategories *categories, QWidget *parent)
    : QWidget(parent), m_comptes(comptes), m_transactions(transactions), m_categories(categories)
{
    auto *boutonNouveau = new QPushButton("Nouveau compte", this);
    boutonNouveau->setProperty("role", "primaire");
    boutonNouveau->setIcon(Theme::icone("plus", Theme::couleurs().fond));
    boutonNouveau->setIconSize(QSize(16, 16));

    auto *raccourciNouveau = new QShortcut(QKeySequence("Ctrl+N"), this);
    connect(raccourciNouveau, &QShortcut::activated, this, &ComptesWidget::nouveau);

    // Carte du patrimoine
    auto *carte = new QFrame(this);
    carte->setProperty("role", "carte");
    m_patrimoine = new QLabel(Format::montant(0.0), carte);
    m_patrimoine->setProperty("role", "chiffre");
    m_nombre = new QLabel(carte);
    m_nombre->setProperty("role", "etiquette");

    auto *colonnePatrimoine = new QVBoxLayout;
    colonnePatrimoine->setSpacing(2);
    colonnePatrimoine->addWidget(Theme::texte("Patrimoine total", "etiquette", carte));
    colonnePatrimoine->addWidget(m_patrimoine);

    auto *ligneCarte = new QHBoxLayout(carte);
    ligneCarte->setContentsMargins(20, 20, 20, 20);
    ligneCarte->addLayout(colonnePatrimoine);
    ligneCarte->addStretch(1);
    // Le nombre de comptes, et dessous la case qui montre les archivés
    auto *colonneNombre = new QVBoxLayout;
    colonneNombre->setSpacing(6);
    colonneNombre->addStretch(1);
    colonneNombre->addWidget(m_nombre, 0, Qt::AlignRight);
    m_voirArchives = new QCheckBox("Afficher les comptes archivés", carte);
    m_voirArchives->setCursor(Qt::PointingHandCursor);
    connect(m_voirArchives, &QCheckBox::toggled, this, &ComptesWidget::rafraichir);
    colonneNombre->addWidget(m_voirArchives, 0, Qt::AlignRight);
    colonneNombre->addStretch(1);
    ligneCarte->addLayout(colonneNombre);

    // Barre d'outils
    m_boutonModifier  = boutonSecondaire("Modifier", "modifier", Theme::couleurs().encre, this);
    m_boutonMonter    = boutonSecondaire("Monter", "monter", Theme::couleurs().encre, this);
    m_boutonDescendre = boutonSecondaire("Descendre", "descendre", Theme::couleurs().encre, this);
    m_boutonSupprimer = boutonSecondaire("Supprimer", "supprimer", Theme::couleurs().rouge, this);
    m_boutonSupprimer->setProperty("role", "danger");
    m_boutonArchiver  = boutonSecondaire("Archiver", "archiver", Theme::couleurs().encre, this);
    m_boutonArchiver->setToolTip("Retire le compte des listes de saisie sans perdre son historique");
    m_boutonVirement  = boutonSecondaire("Virement", "transactions", Theme::couleurs().encre, this);
    m_boutonVirement->setToolTip("Déplacer de l'argent d'un compte à un autre");
    m_boutonTransactions = boutonSecondaire("Ses transactions", "recherche", Theme::couleurs().encre, this);
    m_boutonTransactions->setToolTip("Ouvre l'écran Transactions filtré sur ce compte");

    auto *barreOutils = new QHBoxLayout;
    barreOutils->setSpacing(8);
    barreOutils->addWidget(m_boutonModifier);
    barreOutils->addWidget(m_boutonTransactions);
    barreOutils->addWidget(m_boutonVirement);
    barreOutils->addWidget(m_boutonMonter);
    barreOutils->addWidget(m_boutonDescendre);
    barreOutils->addStretch(1);
    barreOutils->addWidget(m_boutonArchiver);
    barreOutils->addWidget(m_boutonSupprimer);

    // Tableau
    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"Compte", "Type", "Solde initial", "Solde actuel", "Transactions"});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(false);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int colonne = 1; colonne < 5; ++colonne)
        m_table->horizontalHeader()->setSectionResizeMode(colonne, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setMinimumSectionSize(120);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    for (int colonne = 2; colonne < 5; ++colonne)
        m_table->horizontalHeaderItem(colonne)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_vide = new QLabel("Aucun compte pour l'instant. Créez le premier avec le bouton "
                        "Nouveau compte : un portefeuille Mobile Money, une caisse d'espèces, "
                        "un livret d'épargne.", this);
    m_vide->setProperty("role", "vide");
    m_vide->setWordWrap(true);
    m_vide->setAlignment(Qt::AlignCenter);

    auto *raccourciSupprimer = new QShortcut(QKeySequence::Delete, m_table);
    connect(raccourciSupprimer, &QShortcut::activated, this, &ComptesWidget::supprimer);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(36, 30, 36, 28);
    principal->setSpacing(20);
    principal->addWidget(Theme::enTete("Comptes",
                                       "Le solde actuel part du solde initial et suit chaque transaction enregistrée.",
                                       boutonNouveau, this));
    principal->addWidget(carte);
    principal->addLayout(barreOutils);
    principal->addWidget(m_table, 1);
    principal->addWidget(m_vide, 1);

    connect(boutonNouveau,     &QPushButton::clicked, this, &ComptesWidget::nouveau);
    connect(m_boutonModifier,  &QPushButton::clicked, this, &ComptesWidget::modifier);
    connect(m_boutonMonter,    &QPushButton::clicked, this, &ComptesWidget::monter);
    connect(m_boutonDescendre, &QPushButton::clicked, this, &ComptesWidget::descendre);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &ComptesWidget::supprimer);
    connect(m_boutonArchiver,  &QPushButton::clicked, this, &ComptesWidget::basculerArchive);
    connect(m_boutonVirement,  &QPushButton::clicked, this, &ComptesWidget::virement);
    connect(m_boutonTransactions, &QPushButton::clicked, this, &ComptesWidget::voirTransactions);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &ComptesWidget::surSelection);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { modifier(); });

    rafraichir();
}

int ComptesWidget::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0 || m_table->selectedItems().isEmpty())
        return -1;
    return m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
}

void ComptesWidget::selectionner(int id)
{
    for (int ligne = 0; ligne < m_table->rowCount(); ++ligne) {
        if (m_table->item(ligne, 0)->data(Qt::UserRole).toInt() == id) {
            m_table->selectRow(ligne);
            return;
        }
    }
}

void ComptesWidget::majBoutons()
{
    const int ligne = m_table->currentRow();
    const bool choisi = idSelectionne() > 0;
    m_boutonModifier->setEnabled(choisi);
    m_boutonSupprimer->setEnabled(choisi);
    m_boutonMonter->setEnabled(choisi && ligne > 0);
    m_boutonDescendre->setEnabled(choisi && ligne >= 0 && ligne < m_table->rowCount() - 1);
    m_boutonTransactions->setEnabled(choisi);
    m_boutonArchiver->setEnabled(choisi);
    m_boutonVirement->setEnabled(m_comptes->comptesActifs().size() >= 2);
    m_boutonVirement->setToolTip(m_boutonVirement->isEnabled() ? "Déplacer de l'argent d'un compte à un autre"
                                                               : "Il faut au moins deux comptes actifs");

    const auto compte = choisi ? m_comptes->trouver(idSelectionne()) : std::nullopt;
    const bool archive = compte && compte->estArchive();
    m_boutonArchiver->setText(archive ? "Désarchiver" : "Archiver");
}

void ComptesWidget::rafraichir()
{
    const int conserve = idSelectionne();
    const QList<Compte> tous = m_comptes->consulterComptes();
    QList<Compte> liste;
    int archives = 0;
    for (const Compte &c : tous) {
        if (c.estArchive())
            archives++;
        if (!c.estArchive() || m_voirArchives->isChecked())
            liste.append(c);
    }
    m_voirArchives->setVisible(archives > 0);

    m_table->blockSignals(true);
    m_table->setRowCount(0);
    for (const Compte &compte : liste) {
        const int ligne = m_table->rowCount();
        m_table->insertRow(ligne);

        auto *itemNom = new QTableWidgetItem(compte.getNom());
        itemNom->setData(Qt::UserRole, compte.getId());
        itemNom->setFont(QFont("Outfit Medium"));

        auto *itemType = new QTableWidgetItem(Format::typeCompte(compte.getType()));
        auto *itemInitial = new QTableWidgetItem(Format::montant(compte.getSoldeInitial()));

        const double actuel = m_comptes->solde(compte.getId());
        auto *itemActuel = new QTableWidgetItem(Format::montant(actuel));
        itemActuel->setFont(QFont("Outfit SemiBold"));
        if (actuel < 0)
            itemActuel->setForeground(Theme::couleurs().rouge);

        // Un compte archivé reste lisible, en gris, avec sa mention
        if (compte.estArchive()) {
            itemNom->setText(compte.getNom() + "  (archivé)");
            itemNom->setForeground(Theme::couleurs().gris);
            itemType->setForeground(Theme::couleurs().gris);
        }

        auto *itemTransactions =
            new QTableWidgetItem(QString::number(m_comptes->nombreTransactions(compte.getId())));

        for (QTableWidgetItem *item : {itemInitial, itemActuel, itemTransactions})
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_table->setItem(ligne, 0, itemNom);
        m_table->setItem(ligne, 1, itemType);
        m_table->setItem(ligne, 2, itemInitial);
        m_table->setItem(ligne, 3, itemActuel);
        m_table->setItem(ligne, 4, itemTransactions);
    }
    m_table->blockSignals(false);

    m_patrimoine->setText(Format::montant(m_comptes->totalActifs()));
    QString nombre = QString("%1 compte%2").arg(tous.size()).arg(tous.size() > 1 ? "s" : "");
    if (archives > 0)
        nombre += QString(", dont %1 archivé%2").arg(archives).arg(archives > 1 ? "s" : "");
    m_nombre->setText(nombre);

    const bool vide = tous.isEmpty();
    m_table->setVisible(!vide);
    m_vide->setVisible(vide);

    if (conserve > 0)
        selectionner(conserve);
    majBoutons();
}

void ComptesWidget::nouveau()
{
    DialogAjouterCompte formulaire(this);
    if (formulaire.exec() != QDialog::Accepted)
        return;

    Compte compte;
    compte.setNom(formulaire.nomCompte());
    compte.setType(formulaire.typeChoisi());
    compte.setSoldeInitial(formulaire.soldeInitial());
    if (!m_comptes->ajouterCompte(compte)) {
        QMessageBox::warning(this, "Compte", m_comptes->derniereErreur());
        return;
    }

    rafraichir();
    emit donneesModifiees();
    emit message("Compte ajouté");
    selectionner(compte.getId());
}

void ComptesWidget::modifier()
{
    const int id = idSelectionne();
    if (id <= 0)
        return;
    const auto compte = m_comptes->trouver(id);
    if (!compte)
        return;

    DialogAjouterCompte formulaire(this);
    formulaire.remplirFormulaire(*compte);
    if (formulaire.exec() != QDialog::Accepted)
        return;

    Compte modifie = *compte;
    modifie.setNom(formulaire.nomCompte());
    modifie.setType(formulaire.typeChoisi());
    modifie.setSoldeInitial(formulaire.soldeInitial());
    if (!m_comptes->modifierCompte(modifie)) {
        QMessageBox::warning(this, "Compte", m_comptes->derniereErreur());
        return;
    }

    rafraichir();
    emit donneesModifiees();
    emit message("Compte modifié");
}

void ComptesWidget::monter()
{
    deplacer(-1);
}

void ComptesWidget::descendre()
{
    deplacer(1);
}

void ComptesWidget::deplacer(int sens)
{
    const int id = idSelectionne();
    if (id <= 0)
        return;
    if (!m_comptes->deplacerCompte(id, sens))
        return;

    rafraichir();
    emit donneesModifiees();
}

void ComptesWidget::supprimer()
{
    const int id = idSelectionne();
    if (id <= 0)
        return;
    const auto compte = m_comptes->trouver(id);
    if (!compte)
        return;

    // Un compte qui porte des transactions ne se supprime pas : on propose de l'archiver
    const int nb = m_comptes->nombreTransactions(id);
    if (nb > 0) {
        QMessageBox boite(this);
        boite.setIcon(QMessageBox::Information);
        boite.setWindowTitle("Supprimer le compte");
        boite.setText(QString("Le compte %1 porte %2 transaction%3.").arg(compte->getNom()).arg(nb).arg(nb > 1 ? "s" : ""));
        boite.setInformativeText("Le supprimer effacerait son historique et fausserait les budgets passés. "
                                 "Archivé, il disparaît des listes de saisie mais ses transactions restent.");
        QPushButton *archiver = boite.addButton("Archiver le compte", QMessageBox::AcceptRole);
        archiver->setProperty("role", "primaire");
        QPushButton *annuler = boite.addButton("Annuler", QMessageBox::RejectRole);
        boite.setDefaultButton(annuler);
        boite.exec();
        if (boite.clickedButton() == archiver)
            basculerArchive();
        return;
    }

    const QString question = QString("Supprimer le compte %1 ? Cette action ne peut pas être annulée.")
                                 .arg(compte->getNom());
    if (QMessageBox::question(this, "Supprimer", question, QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
        return;

    if (!m_comptes->supprimerCompte(id)) {
        QMessageBox::warning(this, "Compte", m_comptes->derniereErreur());
        return;
    }

    rafraichir();
    emit donneesModifiees();
    emit message("Compte supprimé");
}

void ComptesWidget::surSelection()
{
    majBoutons();
}

void ComptesWidget::basculerArchive()
{
    const auto compte = m_comptes->trouver(idSelectionne());
    if (!compte)
        return;
    const bool archiver = !compte->estArchive();

    // Archiver ne retire pas l'argent du patrimoine : on le dit si le solde n'est pas nul
    const double solde = m_comptes->solde(compte->getId());
    if (archiver && qAbs(solde) >= 1) {
        const QString question = QString("Le compte %1 contient encore %2. Archivé, il continue de compter "
                                         "dans le patrimoine. L'archiver quand même ?")
                                     .arg(compte->getNom(), Format::montant(solde));
        if (QMessageBox::question(this, "Archiver le compte", question, QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::Yes) != QMessageBox::Yes)
            return;
    }

    if (!m_comptes->archiverCompte(compte->getId(), archiver)) {
        QMessageBox::warning(this, "Compte", m_comptes->derniereErreur());
        return;
    }
    rafraichir();
    emit donneesModifiees();
    emit message(archiver ? "Compte archivé" : "Compte sorti des archives");
}

void ComptesWidget::virement()
{
    DialogVirement dialogue(m_transactions, m_comptes, m_categories, this);
    if (idSelectionne() > 0)
        dialogue.choisirSource(idSelectionne());
    if (dialogue.exec() != QDialog::Accepted)
        return;
    rafraichir();
    emit donneesModifiees();
    emit message("Virement enregistré");
}

void ComptesWidget::voirTransactions()
{
    const int id = idSelectionne();
    if (id > 0)
        emit ouvrirTransactions(id);
}
