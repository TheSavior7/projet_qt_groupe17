#include "DialogEcheance.h"
#include "GestionCompte.h"
#include "GestionnaireCategories.h"
#include "Theme.h"
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DialogEcheance::DialogEcheance(GestionCompte *comptes, GestionnaireCategories *categories, QWidget *parent)
    : QDialog(parent), m_comptes(comptes), m_categories(categories)
{
    setWindowTitle("Échéance");
    setMinimumWidth(480);

    m_titre = Theme::texte("Nouvelle échéance", "section", this);

    m_boutonDepense = new QPushButton("Dépense", this);
    m_boutonRevenu = new QPushButton("Revenu", this);
    auto *groupe = new QButtonGroup(this);
    for (QPushButton *bouton : { m_boutonDepense, m_boutonRevenu }) {
        bouton->setCheckable(true);
        bouton->setProperty("role", "segment");
        groupe->addButton(bouton);
    }
    m_boutonDepense->setProperty("position", "debut");
    m_boutonRevenu->setProperty("position", "fin");
    m_boutonDepense->setChecked(true);
    auto *ligneType = new QHBoxLayout;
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
    m_montant->setObjectName("champMontant");

    m_description = new QLineEdit(this);
    m_description->setMaxLength(120);
    m_description->setPlaceholderText("Ex. : Loyer, abonnement internet, salaire");

    m_compte = new QComboBox(this);
    for (const Compte &compte : m_comptes->comptesActifs())
        m_compte->addItem(compte.getNom(), compte.getId());
    m_categorie = new QComboBox(this);

    m_frequence = new QComboBox(this);
    m_frequence->addItem("Chaque semaine", static_cast<int>(Frequence::Hebdomadaire));
    m_frequence->addItem("Chaque mois", static_cast<int>(Frequence::Mensuelle));
    m_frequence->addItem("Chaque année", static_cast<int>(Frequence::Annuelle));
    m_frequence->setCurrentIndex(1);

    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd/MM/yyyy");

    m_active = new QCheckBox("Créer les transactions automatiquement", this);
    m_active->setChecked(true);

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(16);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Description", this), m_description);
    formulaire->addRow(Theme::etiquetteChamp("Compte", this), m_compte);
    formulaire->addRow(Theme::etiquetteChamp("Catégorie", this), m_categorie);
    formulaire->addRow(Theme::etiquetteChamp("Fréquence", this), m_frequence);
    formulaire->addRow(Theme::etiquetteChamp("Prochaine date", this), m_date);
    formulaire->addRow(QString(), m_active);

    auto *aide = Theme::texte("Le jour venu, la transaction est ajoutée toute seule à l'ouverture de "
                              "l'application, puis la date avance d'une période.", "etiquette", this);
    aide->setWordWrap(true);

    m_erreur = Theme::texte("", "alerte", this);
    m_erreur->setWordWrap(true);
    m_erreur->hide();

    auto *annuler = new QPushButton("Annuler", this);
    m_boutonEnregistrer = new QPushButton("Enregistrer", this);
    m_boutonEnregistrer->setProperty("role", "primaire");
    m_boutonEnregistrer->setDefault(true);
    auto *boutons = new QHBoxLayout;
    boutons->addStretch(1);
    boutons->addWidget(annuler);
    boutons->addWidget(m_boutonEnregistrer);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(28, 26, 28, 24);
    principal->setSpacing(16);
    principal->addWidget(m_titre);
    principal->addLayout(ligneType);
    principal->addWidget(m_montant);
    principal->addLayout(formulaire);
    principal->addWidget(aide);
    principal->addWidget(m_erreur);
    principal->addStretch(1);
    principal->addLayout(boutons);

    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_boutonEnregistrer, &QPushButton::clicked, this, &DialogEcheance::verifier);
    connect(m_boutonDepense, &QPushButton::toggled, this, &DialogEcheance::remplirCategories);

    remplirCategories();
}

TypeTransaction DialogEcheance::typeChoisi() const
{
    return m_boutonRevenu->isChecked() ? TypeTransaction::Revenu : TypeTransaction::Depense;
}

void DialogEcheance::remplirCategories()
{
    const int conserve = m_categorie->currentData().toInt();
    m_categorie->clear();
    for (const Categorie &c : m_categories->saisissables()) {
        if (c.getType() == typeChoisi())
            m_categorie->addItem(Theme::pastille(QColor(c.getCouleur())), c.getNom(), c.getId());
    }
    const int index = m_categorie->findData(conserve);
    if (index >= 0)
        m_categorie->setCurrentIndex(index);
}

void DialogEcheance::remplir(const Echeance &e, bool modification)
{
    m_id = modification ? e.getId() : -1;
    if (modification) {
        m_titre->setText("Modifier l'échéance");
        m_boutonEnregistrer->setText("Enregistrer les modifications");
    }
    if (e.getType() == TypeTransaction::Revenu)
        m_boutonRevenu->setChecked(true);
    else
        m_boutonDepense->setChecked(true);
    remplirCategories();

    m_montant->setValue(e.getMontant());
    m_description->setText(e.getDescription());
    // Un compte archivé reste visible ici s'il porte déjà l'échéance
    if (m_compte->findData(e.getCompteId()) < 0) {
        if (const auto compte = m_comptes->trouver(e.getCompteId()))
            m_compte->addItem(compte->getNom() + " (archivé)", compte->getId());
    }
    m_compte->setCurrentIndex(qMax(0, m_compte->findData(e.getCompteId())));
    m_categorie->setCurrentIndex(qMax(0, m_categorie->findData(e.getCategorieId())));
    m_frequence->setCurrentIndex(qMax(0, m_frequence->findData(static_cast<int>(e.getFrequence()))));
    m_date->setDate(e.getProchaineDate());
    m_active->setChecked(e.estActive());
}

Echeance DialogEcheance::echeance() const
{
    Echeance e;
    e.setId(m_id);
    e.setType(typeChoisi());
    e.setMontant(m_montant->value());
    e.setDescription(m_description->text().trimmed());
    e.setCompteId(m_compte->currentData().toInt());
    e.setCategorieId(m_categorie->currentData().toInt());
    e.setFrequence(static_cast<Frequence>(m_frequence->currentData().toInt()));
    e.setProchaineDate(m_date->date());
    e.setActive(m_active->isChecked());
    return e;
}

void DialogEcheance::verifier()
{
    QString raison;
    if (m_compte->count() == 0)
        raison = "Créez d'abord un compte dans l'écran Comptes.";
    else if (m_categorie->count() == 0)
        raison = "Aucune catégorie de ce type : ajoutez-en une dans l'écran Catégories.";
    else if (m_montant->value() <= 0)
        raison = "Le montant doit être supérieur à zéro.";
    else if (m_description->text().trimmed().isEmpty())
        raison = "Donnez une description : c'est elle qu'on retrouvera dans les transactions.";

    if (!raison.isEmpty()) {
        m_erreur->setText(raison);
        m_erreur->show();
        return;
    }
    accept();
}
