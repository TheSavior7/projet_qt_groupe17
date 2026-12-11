#include "DialogTransaction.h"
#include "Categorie.h"
#include "Format.h"
#include "GestionCompte.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include "GestionnaireTransaction.h"
#include "Theme.h"
#include "Transaction.h"
#include <QAbstractSpinBox>
#include <QButtonGroup>
#include <QCompleter>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

DialogTransaction::DialogTransaction(GestionnaireTransaction *transactions, GestionCompte *comptes,
                                     GestionnaireCategories *categories, QWidget *parent)
    : QDialog(parent), m_transactions(transactions), m_comptes(comptes), m_categories(categories)
{
    setWindowTitle("Transaction");
    setMinimumWidth(460);

    m_titre = new QLabel("Nouvelle transaction", this);
    m_titre->setProperty("role", "section");

    // Type de la transaction, en deux boutons qui n'en laissent cocher qu'un
    m_boutonDepense = new QPushButton("Dépense", this);
    m_boutonRevenu  = new QPushButton("Revenu", this);
    auto *groupe = new QButtonGroup(this);
    groupe->setExclusive(true);
    for (QPushButton *bouton : {m_boutonDepense, m_boutonRevenu}) {
        bouton->setCheckable(true);
        bouton->setProperty("role", "segment");
        groupe->addButton(bouton);
    }
    m_boutonDepense->setProperty("position", "debut");
    m_boutonRevenu->setProperty("position", "fin");
    m_boutonDepense->setChecked(true);

    auto *ligneType = new QHBoxLayout;
    ligneType->setContentsMargins(0, 0, 0, 0);
    ligneType->setSpacing(0);
    ligneType->addWidget(m_boutonDepense);
    ligneType->addWidget(m_boutonRevenu);
    ligneType->addStretch(1);

    m_montant = new QDoubleSpinBox(this);
    m_montant->setDecimals(0);
    m_montant->setRange(0.0, 1000000000000.0);
    m_montant->setSuffix(" F CFA");
    m_montant->setGroupSeparatorShown(true);
    m_montant->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_montant->setMinimumHeight(48);
    m_montant->setAlignment(Qt::AlignLeft);
    m_montant->setObjectName("champMontant");   // police plus grande, voir Theme.cpp

    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd/MM/yyyy");

    m_compte = new QComboBox(this);
    for (const Compte &compte : m_comptes->comptesActifs())
        m_compte->addItem(compte.getNom(), compte.getId());

    m_categorie = new QComboBox(this);

    m_description = new QLineEdit(this);
    m_description->setMaxLength(120);
    m_description->setPlaceholderText("Ex. : Courses au marché Dantokpa");
    // Les descriptions déjà tapées sont proposées, et la catégorie suit
    auto *completion = new QCompleter(m_transactions->descriptionsConnues(), this);
    completion->setCaseSensitivity(Qt::CaseInsensitive);
    completion->setFilterMode(Qt::MatchContains);
    m_description->setCompleter(completion);
    connect(completion, QOverload<const QString &>::of(&QCompleter::activated), this,
            &DialogTransaction::suggererCategorie);
    connect(m_description, &QLineEdit::editingFinished, this, &DialogTransaction::suggererCategorie);

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(16);
    formulaire->setVerticalSpacing(12);
    formulaire->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    formulaire->addRow(Theme::etiquetteChamp("Date", this), m_date);
    formulaire->addRow(Theme::etiquetteChamp("Compte", this), m_compte);
    formulaire->addRow(Theme::etiquetteChamp("Description", this), m_description);
    formulaire->addRow(Theme::etiquetteChamp("Catégorie", this), m_categorie);

    m_erreur = new QLabel(this);
    m_erreur->setProperty("role", "alerte");
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *boutonAnnuler = new QPushButton("Annuler", this);
    m_boutonEnregistrer = new QPushButton("Enregistrer", this);
    m_boutonEnregistrer->setProperty("role", "primaire");
    m_boutonEnregistrer->setDefault(true);

    auto *ligneBoutons = new QHBoxLayout;
    ligneBoutons->setSpacing(10);
    ligneBoutons->addStretch(1);
    ligneBoutons->addWidget(boutonAnnuler);
    ligneBoutons->addWidget(m_boutonEnregistrer);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(28, 26, 28, 24);
    principal->setSpacing(16);
    principal->addWidget(m_titre);
    principal->addLayout(ligneType);
    principal->addWidget(m_montant);
    principal->addLayout(formulaire);
    principal->addWidget(m_erreur);
    principal->addStretch(1);
    principal->addLayout(ligneBoutons);

    connect(boutonAnnuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_boutonEnregistrer, &QPushButton::clicked, this, &DialogTransaction::enregistrer);
    connect(m_boutonDepense, &QPushButton::toggled, this, &DialogTransaction::changerType);
    connect(m_boutonRevenu, &QPushButton::toggled, this, &DialogTransaction::changerType);
    connect(m_categorie, QOverload<int>::of(&QComboBox::activated), this, [this]() { m_categorieChoisie = true; });

    remplirCategories();
    m_montant->setFocus();
}

TypeTransaction DialogTransaction::typeChoisi() const
{
    return m_boutonRevenu->isChecked() ? TypeTransaction::Revenu : TypeTransaction::Depense;
}

// La liste ne garde que les catégories du type coché, en conservant celle qui était choisie
void DialogTransaction::remplirCategories()
{
    const int conserve = m_categorie->currentData().toInt();

    m_categorie->blockSignals(true);
    m_categorie->clear();
    for (const Categorie &categorie : m_categories->saisissables()) {
        if (categorie.getType() != typeChoisi())
            continue;
        QColor couleur(categorie.getCouleur());
        if (!couleur.isValid())
            couleur = Theme::couleurs().gris;
        m_categorie->addItem(Theme::pastille(couleur), categorie.getNom(), categorie.getId());
    }
    m_categorie->blockSignals(false);

    const int index = m_categorie->findData(conserve);
    if (index >= 0)
        m_categorie->setCurrentIndex(index);

    majDisponibilite();
}

// Un compte et une catégorie sont nécessaires pour enregistrer
void DialogTransaction::majDisponibilite()
{
    QString raison;
    if (m_compte->count() == 0)
        raison = "Créez d'abord un compte dans l'écran Comptes.";
    else if (m_categorie->count() == 0)
        raison = "Aucune catégorie de ce type : ajoutez-en une dans l'écran Catégories.";

    m_boutonEnregistrer->setEnabled(raison.isEmpty());
    m_erreur->setText(raison);
    m_erreur->setVisible(!raison.isEmpty());
}

void DialogTransaction::changerType()
{
    remplirCategories();
}

void DialogTransaction::choisirCompte(int compteId)
{
    const int index = m_compte->findData(compteId);
    if (index >= 0)
        m_compte->setCurrentIndex(index);
}

void DialogTransaction::modifier(const Transaction &transaction)
{
    m_id = transaction.getId();
    m_titre->setText("Modifier la transaction");
    m_boutonEnregistrer->setText("Enregistrer les modifications");

    if (transaction.getType() == TypeTransaction::Revenu)
        m_boutonRevenu->setChecked(true);
    else
        m_boutonDepense->setChecked(true);
    remplirCategories();

    m_montant->setValue(transaction.getMontant());
    m_date->setDate(transaction.getDate());

    // Une transaction d'un compte archivé se modifie encore : on remet ce compte dans la liste
    if (m_compte->findData(transaction.getCompteId()) < 0) {
        if (const auto compte = m_comptes->trouver(transaction.getCompteId()))
            m_compte->addItem(compte->getNom() + " (archivé)", compte->getId());
    }
    m_categorieChoisie = true;
    const int indexCompte = m_compte->findData(transaction.getCompteId());
    if (indexCompte >= 0)
        m_compte->setCurrentIndex(indexCompte);
    const int indexCategorie = m_categorie->findData(transaction.getCategorieId());
    if (indexCategorie >= 0)
        m_categorie->setCurrentIndex(indexCategorie);

    m_description->setText(transaction.getDescription());
    majDisponibilite();
}

void DialogTransaction::enregistrer()
{
    Transaction transaction(m_compte->currentData().toInt(),
                            m_categorie->currentData().toInt(),
                            m_montant->value(),
                            m_date->date(),
                            m_description->text().trimmed(),
                            typeChoisi());

    // Prévenir avant d'enregistrer une dépense qui ferait dépasser un budget du mois
    if (transaction.getType() == TypeTransaction::Depense) {
        double dejaCompte = 0;
        if (m_id > 0) {
            const auto ancienne = m_transactions->trouver(m_id);
            if (ancienne && ancienne->getCategorieId() == transaction.getCategorieId()
                && ancienne->getType() == TypeTransaction::Depense
                && ancienne->getDate().month() == transaction.getDate().month()
                && ancienne->getDate().year() == transaction.getDate().year())
                dejaCompte = ancienne->getMontant();
        }
        GestionnaireBudgets budgets(m_transactions);
        const QList<AlerteBudget> alertes = budgets.alertesAvant(transaction.getCategorieId(), transaction.getMontant(),
                                                                 transaction.getDate(), dejaCompte);
        if (!alertes.isEmpty()) {
            QStringList lignes;
            for (const AlerteBudget &a : alertes)
                lignes << QString("%1 : %2 sur %3, soit %4 %")
                              .arg(a.nom, Format::montant(a.apres), Format::montant(a.plafond),
                                   QLocale(QLocale::French).toString(a.apres / a.plafond * 100, 'f', 0));
            QMessageBox boite(this);
            boite.setIcon(QMessageBox::Warning);
            boite.setWindowTitle("Budget dépassé");
            boite.setText(alertes.size() > 1 ? "Cette dépense fait dépasser deux budgets ou plus."
                                             : "Cette dépense fait dépasser un budget.");
            boite.setInformativeText(lignes.join("\n") + "\n\nEnregistrer quand même ?");
            QPushButton *oui = boite.addButton("Enregistrer quand même", QMessageBox::AcceptRole);
            QPushButton *non = boite.addButton("Revoir le montant", QMessageBox::RejectRole);
            boite.setDefaultButton(non);
            boite.exec();
            if (boite.clickedButton() != oui)
                return;
        }
    }

    bool reussite = false;
    if (m_id > 0) {
        transaction.setId(m_id);
        reussite = m_transactions->modifierTransaction(transaction);
    } else {
        reussite = m_transactions->enregistrerTransaction(transaction);
    }

    if (!reussite) {
        m_erreur->setText(m_transactions->derniereErreur());
        m_erreur->show();
        return;
    }
    accept();
}

void DialogTransaction::suggererCategorie()
{
    if (m_categorieChoisie)
        return;
    const int habituelle = m_transactions->categorieHabituelle(m_description->text(), typeChoisi());
    const int index = m_categorie->findData(habituelle);
    if (index >= 0)
        m_categorie->setCurrentIndex(index);
}
