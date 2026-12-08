#include "DialogVirement.h"
#include "Format.h"
#include "GestionCompte.h"
#include "GestionnaireCategories.h"
#include "GestionnaireTransaction.h"
#include "Theme.h"
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DialogVirement::DialogVirement(GestionnaireTransaction *transactions, GestionCompte *comptes,
                               GestionnaireCategories *categories, QWidget *parent)
    : QDialog(parent), m_transactions(transactions), m_comptes(comptes), m_categories(categories)
{
    setWindowTitle("Virement");
    setMinimumWidth(460);

    m_montant = new QDoubleSpinBox(this);
    m_montant->setDecimals(0);
    m_montant->setRange(0.0, 1e12);
    m_montant->setSuffix(" F CFA");
    m_montant->setGroupSeparatorShown(true);
    m_montant->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_montant->setMinimumHeight(48);
    m_montant->setObjectName("champMontant");

    m_source = new QComboBox(this);
    m_destination = new QComboBox(this);
    for (const Compte &c : m_comptes->comptesActifs()) {
        const QString texte = c.getNom() + "  (" + Format::montant(m_comptes->solde(c.getId())) + ")";
        m_source->addItem(texte, c.getId());
        m_destination->addItem(texte, c.getId());
    }
    if (m_destination->count() > 1)
        m_destination->setCurrentIndex(1);

    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd/MM/yyyy");
    m_description = new QLineEdit(this);
    m_description->setMaxLength(120);
    m_description->setPlaceholderText("Ex. : Retrait au guichet Mobile Money");

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(16);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Depuis", this), m_source);
    formulaire->addRow(Theme::etiquetteChamp("Vers", this), m_destination);
    formulaire->addRow(Theme::etiquetteChamp("Date", this), m_date);
    formulaire->addRow(Theme::etiquetteChamp("Description", this), m_description);

    auto *aide = Theme::texte("Le virement crée une sortie sur le premier compte et une entrée sur le second. "
                              "Il ne compte ni dans les revenus, ni dans les dépenses, ni dans les budgets.",
                              "etiquette", this);
    aide->setWordWrap(true);
    m_erreur = Theme::texte("", "alerte", this);
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *annuler = new QPushButton("Annuler", this);
    auto *valider = new QPushButton("Faire le virement", this);
    valider->setProperty("role", "primaire");
    valider->setDefault(true);
    auto *boutons = new QHBoxLayout;
    boutons->addStretch(1);
    boutons->addWidget(annuler);
    boutons->addWidget(valider);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(28, 26, 28, 24);
    principal->setSpacing(16);
    principal->addWidget(Theme::texte("Virement entre comptes", "section", this));
    principal->addWidget(m_montant);
    principal->addLayout(formulaire);
    principal->addWidget(aide);
    principal->addWidget(m_erreur);
    principal->addStretch(1);
    principal->addLayout(boutons);

    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(valider, &QPushButton::clicked, this, &DialogVirement::enregistrer);
    m_montant->setFocus();
}

void DialogVirement::choisirSource(int compteId)
{
    const int index = m_source->findData(compteId);
    if (index < 0)
        return;
    m_source->setCurrentIndex(index);
    if (m_destination->currentIndex() == index && m_destination->count() > 1)
        m_destination->setCurrentIndex(index == 0 ? 1 : 0);
}

void DialogVirement::enregistrer()
{
    QString raison;
    if (m_source->count() < 2)
        raison = "Il faut au moins deux comptes pour faire un virement.";
    else if (m_montant->value() <= 0)
        raison = "Le montant doit être supérieur à zéro.";
    else if (m_source->currentData() == m_destination->currentData())
        raison = "Choisissez deux comptes différents.";
    if (raison.isEmpty()
        && !m_transactions->enregistrerVirement(m_source->currentData().toInt(),
                                                m_destination->currentData().toInt(), m_montant->value(),
                                                m_date->date(), m_description->text(),
                                                m_categories->idVirement(TypeTransaction::Depense),
                                                m_categories->idVirement(TypeTransaction::Revenu)))
        raison = m_transactions->derniereErreur();

    if (!raison.isEmpty()) {
        m_erreur->setText(raison);
        m_erreur->show();
        return;
    }
    accept();
}
