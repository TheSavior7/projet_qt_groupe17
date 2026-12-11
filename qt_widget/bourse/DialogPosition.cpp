#include "DialogPosition.h"
#include "Format.h"
#include "GestionnaireBourse.h"
#include "Theme.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

DialogPosition::DialogPosition(GestionnaireBourse *bourse, int titreId, QWidget *parent)
    : QDialog(parent), m_bourse(bourse)
{
    setWindowTitle("Position");
    setMinimumWidth(480);

    m_titre = Theme::texte("Nouvelle position", "section", this);
    m_valeur = new QComboBox(this);
    for (const Titre &t : m_bourse->titres())
        m_valeur->addItem(t.nom + "  ·  " + t.symbole, t.id);
    if (titreId > 0)
        m_valeur->setCurrentIndex(qMax(0, m_valeur->findData(titreId)));

    m_quantite = new QDoubleSpinBox(this);
    m_quantite->setDecimals(4);
    m_quantite->setRange(0, 1e9);
    m_quantite->setValue(1);
    m_quantite->setButtonSymbols(QAbstractSpinBox::NoButtons);

    m_prix = new QDoubleSpinBox(this);
    m_prix->setDecimals(4);
    m_prix->setRange(0, 1e9);
    m_prix->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_prix->setGroupSeparatorShown(true);

    // Les cours fournis s'arrêtent à leur dernier relevé : on part de ce jour-là
    const QDate dernier = m_bourse->dernierJourCote();
    m_date = new QDateEdit(dernier.isValid() ? dernier : QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd/MM/yyyy");
    m_date->setMaximumDate(QDate::currentDate());

    m_frais = new QDoubleSpinBox(this);
    m_frais->setDecimals(0);
    m_frais->setRange(0, 1e10);
    m_frais->setSuffix(" F CFA");
    m_frais->setGroupSeparatorShown(true);
    m_frais->setButtonSymbols(QAbstractSpinBox::NoButtons);

    auto *formulaire = new QFormLayout;
    formulaire->setHorizontalSpacing(16);
    formulaire->setVerticalSpacing(12);
    formulaire->addRow(Theme::etiquetteChamp("Titre", this), m_valeur);
    formulaire->addRow(Theme::etiquetteChamp("Date d'achat", this), m_date);
    formulaire->addRow(Theme::etiquetteChamp("Quantité", this), m_quantite);
    formulaire->addRow(Theme::etiquetteChamp("Prix unitaire", this), m_prix);
    formulaire->addRow(Theme::etiquetteChamp("Frais", this), m_frais);

    m_resume = Theme::texte("", "etiquette", this);
    m_resume->setWordWrap(true);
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
    principal->addWidget(m_resume);
    principal->addWidget(m_erreur);
    principal->addStretch(1);
    principal->addLayout(boutons);

    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(enregistrer, &QPushButton::clicked, this, &DialogPosition::verifier);
    connect(m_valeur, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        m_prixTouche = false;
        proposerPrix();
    });
    connect(m_date, &QDateEdit::dateChanged, this, [this]() {
        if (!m_prixTouche)
            proposerPrix();
    });
    connect(m_prix, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &DialogPosition::majResume);
    connect(m_prix, &QDoubleSpinBox::editingFinished, this, [this]() { m_prixTouche = true; });
    connect(m_quantite, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &DialogPosition::majResume);
    connect(m_frais, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &DialogPosition::majResume);

    proposerPrix();
}

void DialogPosition::proposerPrix()
{
    const auto titre = m_bourse->trouverTitre(m_valeur->currentData().toInt());
    if (!titre)
        return;
    m_prix->setSuffix(" " + titre->devise);
    if (const auto b = m_bourse->coursAu(titre->id, m_date->date()))
        m_prix->setValue(b->cloture);
    majResume();
}

void DialogPosition::majResume()
{
    const auto titre = m_bourse->trouverTitre(m_valeur->currentData().toInt());
    if (!titre)
        return;
    const double taux = m_bourse->tauxEnFcfa(titre->devise, m_date->date());
    const double total = m_quantite->value() * m_prix->value() * taux + m_frais->value();
    QString texte = "Coût de revient : " + Format::montant(total);
    if (titre->devise != "XOF")
        texte += QString("  (1 %1 = %2 F CFA ce jour-là)")
                     .arg(titre->devise, QLocale(QLocale::French).toString(taux, 'f', 2));
    m_resume->setText(texte);
}

void DialogPosition::remplir(const Position &p)
{
    m_id = p.getId();
    m_titre->setText("Modifier la position");
    m_valeur->setCurrentIndex(qMax(0, m_valeur->findData(p.getTitreId())));
    m_date->setDate(p.getDateAchat());
    m_quantite->setValue(p.getQuantite());
    m_prix->setValue(p.getPrixAchat());
    m_frais->setValue(p.getFrais());
    m_prixTouche = true;
    majResume();
}

Position DialogPosition::position() const
{
    Position p;
    p.setId(m_id);
    p.setTitreId(m_valeur->currentData().toInt());
    p.setQuantite(m_quantite->value());
    p.setPrixAchat(m_prix->value());
    p.setFrais(m_frais->value());
    p.setDateAchat(m_date->date());
    return p;
}

void DialogPosition::verifier()
{
    QString raison;
    if (m_valeur->count() == 0)
        raison = "Aucun titre disponible. Importez d'abord des cours.";
    else if (m_quantite->value() <= 0)
        raison = "La quantité doit être supérieure à zéro.";
    else if (m_prix->value() <= 0)
        raison = "Le prix unitaire doit être supérieur à zéro.";
    if (!raison.isEmpty()) {
        m_erreur->setText(raison);
        m_erreur->show();
        return;
    }
    accept();
}
