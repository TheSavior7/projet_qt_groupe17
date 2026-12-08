#include "DialogObjectif.h"
#include "GestionCompte.h"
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

DialogObjectif::DialogObjectif(GestionCompte *comptes, QWidget *parent)
    : QDialog(parent), m_comptes(comptes)
{
    setWindowTitle("Objectif d'épargne");
    setMinimumWidth(460);

    m_titre = Theme::texte("Nouvel objectif", "section", this);
    m_nom = new QLineEdit(this);
    m_nom->setMaxLength(40);
    m_nom->setPlaceholderText("Ex. : Épargne de précaution, moto, rentrée scolaire");
    m_cible = new QDoubleSpinBox(this);
    m_cible->setDecimals(0);
    m_cible->setRange(0, 1e12);
    m_cible->setSingleStep(10000);
    m_cible->setSuffix(" F CFA");
    m_cible->setGroupSeparatorShown(true);
    m_cible->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_echeance = new QDateEdit(QDate::currentDate().addYears(1), this);
    m_echeance->setCalendarPopup(true);
    m_echeance->setDisplayFormat("dd/MM/yyyy");
    m_compte = new QComboBox(this);
    for (const Compte &c : m_comptes->comptesActifs())
        m_compte->addItem(c.getNom(), c.getId());

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(16);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Nom", this), m_nom);
    formulaire->addRow(Theme::etiquetteChamp("Montant visé", this), m_cible);
    formulaire->addRow(Theme::etiquetteChamp("À atteindre le", this), m_echeance);
    formulaire->addRow(Theme::etiquetteChamp("Compte suivi", this), m_compte);

    auto *aide = Theme::texte("L'avancement est le solde du compte suivi. Choisissez un compte réservé "
                              "à cet objectif, un livret par exemple.", "etiquette", this);
    aide->setWordWrap(true);
    m_erreur = Theme::texte("", "alerte", this);
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *annuler = new QPushButton("Annuler", this);
    auto *enregistrer = new QPushButton("Enregistrer", this);
    enregistrer->setProperty("role", "primaire");
    enregistrer->setDefault(true);
    auto *boutons = new QHBoxLayout;
    boutons->addStretch(1);
    boutons->addWidget(annuler);
    boutons->addWidget(enregistrer);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(28, 26, 28, 24);
    principal->setSpacing(16);
    principal->addWidget(m_titre);
    principal->addLayout(formulaire);
    principal->addWidget(aide);
    principal->addWidget(m_erreur);
    principal->addStretch(1);
    principal->addLayout(boutons);

    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(enregistrer, &QPushButton::clicked, this, &DialogObjectif::verifier);
}

void DialogObjectif::remplir(const Objectif &o)
{
    m_id = o.getId();
    m_titre->setText("Modifier l'objectif");
    m_nom->setText(o.getNom());
    m_cible->setValue(o.getCible());
    m_echeance->setDate(o.getEcheance());
    if (m_compte->findData(o.getCompteId()) < 0) {
        if (const auto compte = m_comptes->trouver(o.getCompteId()))
            m_compte->addItem(compte->getNom() + " (archivé)", compte->getId());
    }
    m_compte->setCurrentIndex(qMax(0, m_compte->findData(o.getCompteId())));
}

Objectif DialogObjectif::objectif() const
{
    Objectif o;
    o.setId(m_id);
    o.setNom(m_nom->text().simplified());
    o.setCible(m_cible->value());
    o.setEcheance(m_echeance->date());
    o.setCompteId(m_compte->currentData().toInt());
    return o;
}

void DialogObjectif::verifier()
{
    QString raison;
    if (m_nom->text().trimmed().isEmpty())
        raison = "Donnez un nom à l'objectif.";
    else if (m_cible->value() <= 0)
        raison = "Le montant visé doit être supérieur à zéro.";
    else if (m_compte->count() == 0)
        raison = "Créez d'abord un compte dans l'écran Comptes.";
    else if (m_echeance->date() <= QDate::currentDate())
        raison = "Choisissez une date à venir.";
    if (!raison.isEmpty()) {
        m_erreur->setText(raison);
        m_erreur->show();
        return;
    }
    accept();
}
