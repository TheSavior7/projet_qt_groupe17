#include "BourseWidget.h"
#include "DialogPosition.h"
#include "Format.h"
#include "GraphiqueCours.h"
#include "Theme.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

QString pourcent(double valeur, bool signe = true)
{
    return QString(signe && valeur >= 0 ? "+" : "") + QLocale(QLocale::French).toString(valeur, 'f', 2) + " %";
}

QString prix(double valeur, const QString &devise)
{
    const int decimales = valeur >= 1000 ? 0 : (valeur >= 10 ? 2 : 4);
    return QLocale(QLocale::French).toString(valeur, 'f', decimales) + " " + devise;
}

QFrame *carte(QWidget *parent)
{
    auto *c = new QFrame(parent);
    c->setProperty("role", "carte");
    return c;
}

QTableWidget *tableau(int colonnes, const QStringList &entetes, QWidget *parent)
{
    auto *t = new QTableWidget(0, colonnes, parent);
    t->setHorizontalHeaderLabels(entetes);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setShowGrid(false);
    t->verticalHeader()->hide();
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QHeaderView *h = t->horizontalHeader();
    h->setHighlightSections(false);
    h->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return t;
}

QTableWidgetItem *cellule(const QString &texte, bool aDroite = false)
{
    auto *item = new QTableWidgetItem(texte);
    item->setTextAlignment((aDroite ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    return item;
}

} // namespace

BourseWidget::BourseWidget(GestionnaireBourse *bourse, QWidget *parent)
    : QWidget(parent), m_bourse(bourse)
{
    m_boutonNouvelle = new QPushButton("Nouvelle position", this);
    m_boutonNouvelle->setProperty("role", "primaire");
    m_boutonNouvelle->setIcon(Theme::icone("plus", Theme::couleurs().fond));
    m_boutonNouvelle->setIconSize(QSize(16, 16));
    m_boutonNouvelle->setCursor(Qt::PointingHandCursor);
    m_boutonNouvelle->setToolTip("Ctrl+N");
    connect(m_boutonNouvelle, &QPushButton::clicked, this, &BourseWidget::nouvellePosition);
    auto *raccourci = new QShortcut(QKeySequence("Ctrl+N"), this);
    raccourci->setContext(Qt::WidgetWithChildrenShortcut);
    connect(raccourci, &QShortcut::activated, this, &BourseWidget::nouvellePosition);

    auto *contenu = new QWidget;
    auto *colonne = new QVBoxLayout(contenu);
    colonne->setContentsMargins(36, 32, 36, 28);
    colonne->setSpacing(20);
    colonne->addWidget(Theme::enTete("Bourse",
                                     "Vos actions, indices et or, valorisés en F CFA au dernier cours connu. "
                                     "Les cours sont fournis avec l'application : aucune connexion n'est nécessaire.",
                                     m_boutonNouvelle, contenu));
    colonne->addWidget(construireCartes());
    colonne->addWidget(construireMarche());
    colonne->addWidget(construirePortefeuille());

    auto *defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setWidget(contenu);
    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(0, 0, 0, 0);
    page->addWidget(defilement);

    rafraichir();
}

QWidget *BourseWidget::construireCartes()
{
    auto *ligne = new QWidget(this);
    auto *grille = new QHBoxLayout(ligne);
    grille->setContentsMargins(0, 0, 0, 0);
    grille->setSpacing(16);

    auto bloc = [&](const QString &titre, QLabel *&chiffre, QLabel *&detail) {
        QFrame *c = carte(ligne);
        auto *v = new QVBoxLayout(c);
        v->setContentsMargins(22, 18, 22, 18);
        v->setSpacing(4);
        v->addWidget(Theme::texte(titre, "etiquette", c));
        chiffre = Theme::texte("", "chiffre", c);
        v->addWidget(chiffre);
        detail = Theme::texte("", "etiquette", c);
        v->addWidget(detail);
        grille->addWidget(c, 1);
    };
    QLabel *detailValeur = nullptr;
    bloc("Valeur du portefeuille", m_valeur, detailValeur);
    detailValeur->setObjectName("detailValeur");
    bloc("Plus-value latente", m_plusValue, m_detailPlusValue);
    bloc("Cours connus jusqu'au", m_dateCours, m_detailCours);
    return ligne;
}

QWidget *BourseWidget::construireMarche()
{
    auto *ligne = new QWidget(this);
    auto *h = new QHBoxLayout(ligne);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(16);

    // Liste des titres, à gauche
    m_titres = tableau(3, { "Titre", "Cours", "Jour" }, ligne);
    m_titres->setFixedWidth(330);
    m_titres->verticalHeader()->setDefaultSectionSize(48);
    m_titres->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_titres->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_titres->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    for (int colonne : { 1, 2 })
        m_titres->horizontalHeaderItem(colonne)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(m_titres, &QTableWidget::itemSelectionChanged, this, &BourseWidget::majGraphique);
    h->addWidget(m_titres);

    // Graphique, à droite
    QFrame *c = carte(ligne);
    auto *v = new QVBoxLayout(c);
    v->setContentsMargins(22, 18, 22, 16);
    v->setSpacing(10);

    auto *entete = new QHBoxLayout;
    auto *noms = new QVBoxLayout;
    noms->setSpacing(2);
    m_nomTitre = Theme::texte("", "section", c);
    m_detailTitre = Theme::texte("", "etiquette", c);
    noms->addWidget(m_nomTitre);
    noms->addWidget(m_detailTitre);
    entete->addLayout(noms, 1);

    m_periodes = new QButtonGroup(this);
    const QList<QPair<QString, int>> periodes = { { "1M", 31 }, { "6M", 183 }, { "1A", 365 }, { "5A", 1827 }, { "Tout", 0 } };
    auto *segments = new QHBoxLayout;
    segments->setSpacing(0);
    for (int i = 0; i < periodes.size(); i++) {
        auto *b = new QPushButton(periodes[i].first, c);
        b->setProperty("role", "segment");
        if (i == 0)
            b->setProperty("position", "debut");
        else if (i == periodes.size() - 1)
            b->setProperty("position", "fin");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setChecked(periodes[i].second == m_jours);
        m_periodes->addButton(b, periodes[i].second);
        segments->addWidget(b);
    }
    connect(m_periodes, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int jours) {
        m_jours = jours;
        majGraphique();
    });
    entete->addLayout(segments);
    v->addLayout(entete);

    m_graphique = new GraphiqueCours(c);
    m_graphique->setMinimumHeight(340);
    v->addWidget(m_graphique, 1);

    auto *pied = new QHBoxLayout;
    m_moyennes = new QCheckBox("Moyennes mobiles sur 20 et 50 bougies", c);
    m_moyennes->setChecked(true);
    m_moyennes->setCursor(Qt::PointingHandCursor);
    connect(m_moyennes, &QCheckBox::toggled, m_graphique, &GraphiqueCours::afficherMoyennes);
    pied->addWidget(m_moyennes);
    pied->addStretch(1);
    pied->addWidget(Theme::texte("Pointillé : votre prix de revient", "etiquette", c));
    v->addLayout(pied);

    h->addWidget(c, 1);
    return ligne;
}

QWidget *BourseWidget::construirePortefeuille()
{
    auto *bloc = new QWidget(this);
    auto *v = new QVBoxLayout(bloc);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);

    auto *barre = new QHBoxLayout;
    barre->addWidget(Theme::texte("Portefeuille", "section", bloc));
    barre->addStretch(1);
    auto *importer = new QPushButton("Importer des cours", bloc);
    importer->setIcon(Theme::icone("importer", Theme::couleurs().encre));
    importer->setToolTip("Fichier CSV : date;ouverture;haut;bas;cloture;volume");
    m_boutonModifier = new QPushButton("Modifier", bloc);
    m_boutonSupprimer = new QPushButton("Supprimer", bloc);
    m_boutonSupprimer->setProperty("role", "danger");
    for (QPushButton *b : { importer, m_boutonModifier, m_boutonSupprimer }) {
        b->setCursor(Qt::PointingHandCursor);
        barre->addWidget(b);
    }
    connect(importer, &QPushButton::clicked, this, &BourseWidget::importerCours);
    connect(m_boutonModifier, &QPushButton::clicked, this, &BourseWidget::modifierPosition);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &BourseWidget::supprimerPosition);
    v->addLayout(barre);

    m_positions = tableau(7, { "Titre", "Quantité", "Coût de revient", "Dernier cours", "Valeur", "Plus-value", "Évolution" }, bloc);
    m_positions->verticalHeader()->setDefaultSectionSize(46);
    m_positions->setMinimumHeight(220);
    QHeaderView *h = m_positions->horizontalHeader();
    h->setSectionResizeMode(QHeaderView::Stretch);
    for (int colonne = 1; colonne < 7; colonne++)
        m_positions->horizontalHeaderItem(colonne)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(m_positions, &QTableWidget::itemSelectionChanged, this, &BourseWidget::majBoutons);
    connect(m_positions, &QTableWidget::itemDoubleClicked, this, &BourseWidget::modifierPosition);
    auto *touche = new QShortcut(QKeySequence::Delete, m_positions);
    touche->setContext(Qt::WidgetShortcut);
    connect(touche, &QShortcut::activated, this, &BourseWidget::supprimerPosition);

    m_videPositions = Theme::texte("Aucune position pour l'instant.\n"
                                   "Choisissez un titre dans la liste, puis Nouvelle position.",
                                   "vide", m_positions->viewport());
    m_videPositions->setAlignment(Qt::AlignCenter);
    auto *zoneVide = new QVBoxLayout(m_positions->viewport());
    zoneVide->addWidget(m_videPositions);
    v->addWidget(m_positions);
    return bloc;
}

void BourseWidget::rafraichir()
{
    majTitres();
    majPortefeuille();
    majGraphique();
    majBoutons();
}

void BourseWidget::majTitres()
{
    const int choisi = titreSelectionne();
    const Couleurs &c = Theme::couleurs();
    m_titres->blockSignals(true);
    m_titres->setRowCount(0);
    for (const Titre &t : m_bourse->titres()) {
        // Les marchés n'ont pas tous coté le même dernier jour : on prend les deux dernières séances du titre
        const QList<Bougie> derniers = m_bourse->cours(t.id, m_bourse->dernierJourCote().addDays(-40));
        const int ligne = m_titres->rowCount();
        m_titres->insertRow(ligne);
        auto *nom = cellule(t.nom);
        nom->setData(Qt::UserRole, t.id);
        nom->setToolTip(t.symbole + " · " + t.place + " · prix en " + t.devise);
        m_titres->setItem(ligne, 0, nom);
        if (derniers.size() >= 2) {
            const double avant = derniers[derniers.size() - 2].cloture;
            const double maintenant = derniers.last().cloture;
            const double variation = (maintenant - avant) / avant * 100;
            m_titres->setItem(ligne, 1, cellule(prix(maintenant, t.devise), true));
            auto *jour = cellule(pourcent(variation), true);
            jour->setForeground(variation >= 0 ? c.vert : c.rouge);
            m_titres->setItem(ligne, 2, jour);
        }
    }
    int ligneChoisie = 0;
    for (int i = 0; i < m_titres->rowCount(); i++) {
        if (m_titres->item(i, 0)->data(Qt::UserRole).toInt() == choisi)
            ligneChoisie = i;
    }
    if (m_titres->rowCount() > 0)
        m_titres->selectRow(ligneChoisie);
    m_titres->blockSignals(false);
}

void BourseWidget::majPortefeuille()
{
    const Couleurs &c = Theme::couleurs();
    const int choisie = positionSelectionnee();
    m_positions->setRowCount(0);
    double valeur = 0, cout = 0;
    for (const Position &p : m_bourse->positions()) {
        const auto t = m_bourse->trouverTitre(p.getTitreId());
        if (!t)
            continue;
        const Valorisation v = m_bourse->valoriser(p);
        valeur += v.valeur;
        cout += v.coutRevient;
        const int ligne = m_positions->rowCount();
        m_positions->insertRow(ligne);
        auto *nom = cellule(t->nom);
        nom->setData(Qt::UserRole, p.getId());
        nom->setToolTip("Acheté le " + Format::date(p.getDateAchat()) + " à " + prix(p.getPrixAchat(), t->devise));
        m_positions->setItem(ligne, 0, nom);
        m_positions->setItem(ligne, 1, cellule(QLocale(QLocale::French).toString(p.getQuantite(), 'g', 10), true));
        m_positions->setItem(ligne, 2, cellule(Format::montant(v.coutRevient), true));
        m_positions->setItem(ligne, 3, cellule(prix(v.dernierCours, t->devise), true));
        m_positions->setItem(ligne, 4, cellule(Format::montant(v.valeur), true));
        auto *pv = cellule((v.plusValue >= 0 ? "+" : "") + Format::montant(v.plusValue), true);
        auto *pc = cellule(pourcent(v.pourcentage), true);
        pv->setForeground(v.plusValue >= 0 ? c.vert : c.rouge);
        pc->setForeground(v.plusValue >= 0 ? c.vert : c.rouge);
        m_positions->setItem(ligne, 5, pv);
        m_positions->setItem(ligne, 6, pc);
        if (p.getId() == choisie)
            m_positions->selectRow(ligne);
    }
    m_videPositions->setVisible(m_positions->rowCount() == 0);
    m_positions->setFixedHeight(qMax(220, 48 + m_positions->rowCount() * 46));

    m_valeur->setText(Format::montant(valeur));
    if (auto *detail = findChild<QLabel *>("detailValeur"))
        detail->setText(QString("%1 position%2").arg(m_positions->rowCount()).arg(m_positions->rowCount() > 1 ? "s" : ""));
    const double plusValue = valeur - cout;
    m_plusValue->setText((plusValue >= 0 ? "+" : "") + Format::montant(plusValue));
    Theme::changerRole(m_plusValue, plusValue < 0 ? "chiffreAlerte" : "chiffre");
    m_detailPlusValue->setText(cout > 0 ? pourcent(plusValue / cout * 100) + " sur " + Format::montant(cout) + " investis"
                                        : "Gain ou perte si vous vendiez au dernier cours");

    const QDate dernier = m_bourse->dernierJourCote();
    m_dateCours->setText(dernier.isValid() ? QLocale(QLocale::French).toString(dernier, "d MMMM yyyy") : "-");
    const double dollar = m_bourse->tauxEnFcfa("USD", dernier);
    m_detailCours->setText(QString("1 USD = %1 F CFA, 1 EUR = 655,957 F CFA")
                               .arg(QLocale(QLocale::French).toString(dollar, 'f', 2)));
}

void BourseWidget::majGraphique()
{
    const auto titre = m_bourse->trouverTitre(titreSelectionne());
    if (!titre) {
        m_nomTitre->setText("Aucun titre");
        m_detailTitre->clear();
        m_graphique->definir({}, m_jours, QString());
        return;
    }
    const QList<Bougie> tout = m_bourse->cours(titre->id);
    m_graphique->definir(tout, m_jours, titre->devise);
    m_nomTitre->setText(titre->nom + "  ·  " + titre->symbole);

    // Variation sur la période affichée
    QString detail = titre->place + " · prix en " + titre->devise;
    if (!tout.isEmpty()) {
        const QDate debut = m_jours > 0 ? tout.last().date.addDays(-m_jours) : tout.first().date;
        double depart = tout.first().cloture;
        for (const Bougie &b : tout) {
            if (b.date >= debut) {
                depart = b.cloture;
                break;
            }
        }
        const double variation = (tout.last().cloture - depart) / depart * 100;
        detail += " · " + pourcent(variation) + " sur la période";
    }
    m_detailTitre->setText(detail);

    // Prix de revient moyen si on détient ce titre
    double quantite = 0, montant = 0;
    for (const Position &p : m_bourse->positions()) {
        if (p.getTitreId() == titre->id) {
            quantite += p.getQuantite();
            montant += p.getQuantite() * p.getPrixAchat();
        }
    }
    m_graphique->definirPrixRevient(quantite > 0 ? montant / quantite : 0);
}

void BourseWidget::majBoutons()
{
    const bool choisie = positionSelectionnee() > 0;
    m_boutonModifier->setEnabled(choisie);
    m_boutonSupprimer->setEnabled(choisie);
}

int BourseWidget::titreSelectionne() const
{
    const QList<QTableWidgetItem *> choix = m_titres->selectedItems();
    if (choix.isEmpty())
        return -1;
    return m_titres->item(choix.first()->row(), 0)->data(Qt::UserRole).toInt();
}

int BourseWidget::positionSelectionnee() const
{
    const QList<QTableWidgetItem *> choix = m_positions->selectedItems();
    if (choix.isEmpty())
        return -1;
    return m_positions->item(choix.first()->row(), 0)->data(Qt::UserRole).toInt();
}

void BourseWidget::choisirTitre(int titreId)
{
    for (int i = 0; i < m_titres->rowCount(); i++) {
        if (m_titres->item(i, 0)->data(Qt::UserRole).toInt() == titreId)
            m_titres->selectRow(i);
    }
}

void BourseWidget::choisirPeriode(int jours)
{
    if (QAbstractButton *b = m_periodes->button(jours)) {
        b->setChecked(true);
        m_jours = jours;
        majGraphique();
    }
}

void BourseWidget::nouvellePosition()
{
    DialogPosition dialogue(m_bourse, titreSelectionne(), this);
    if (dialogue.exec() != QDialog::Accepted)
        return;
    Position p = dialogue.position();
    if (!m_bourse->ajouter(p)) {
        QMessageBox::warning(this, "Position", m_bourse->derniereErreur());
        return;
    }
    rafraichir();
    emit donneesModifiees();
    emit message("Position ajoutée au portefeuille");
}

void BourseWidget::modifierPosition()
{
    const int id = positionSelectionnee();
    if (id <= 0)
        return;
    for (const Position &p : m_bourse->positions()) {
        if (p.getId() != id)
            continue;
        DialogPosition dialogue(m_bourse, p.getTitreId(), this);
        dialogue.remplir(p);
        if (dialogue.exec() != QDialog::Accepted)
            return;
        if (!m_bourse->modifier(dialogue.position())) {
            QMessageBox::warning(this, "Position", m_bourse->derniereErreur());
            return;
        }
        rafraichir();
        emit donneesModifiees();
        emit message("Position modifiée");
        return;
    }
}

void BourseWidget::supprimerPosition()
{
    const int id = positionSelectionnee();
    if (id <= 0)
        return;
    const QString nom = m_positions->item(m_positions->currentRow(), 0)->text();
    if (QMessageBox::question(this, "Supprimer la position",
                              "Retirer la position " + nom + " du portefeuille ?")
        != QMessageBox::Yes)
        return;
    if (!m_bourse->supprimer(id)) {
        QMessageBox::warning(this, "Position", m_bourse->derniereErreur());
        return;
    }
    rafraichir();
    emit donneesModifiees();
    emit message("Position supprimée");
}

void BourseWidget::importerCours()
{
    const QString chemin = QFileDialog::getOpenFileName(this, "Importer des cours", QString(),
                                                        "Fichiers CSV (*.csv *.txt)");
    if (chemin.isEmpty())
        return;
    bool ok = false;
    const QString symbole = QInputDialog::getText(this, "Importer des cours",
                                                  "Symbole du titre (un symbole existant est complété) :",
                                                  QLineEdit::Normal, QFileInfo(chemin).baseName().toUpper(), &ok)
                                .trimmed().toUpper();
    if (!ok || symbole.isEmpty())
        return;
    QString devise = "XOF";
    if (const auto existant = m_bourse->trouverSymbole(symbole)) {
        devise = existant->devise;
    } else {
        devise = QInputDialog::getItem(this, "Importer des cours", "Devise des prix :",
                                       { "XOF", "EUR", "USD" }, 0, false, &ok);
        if (!ok)
            return;
    }
    const int n = m_bourse->importerCours(chemin, symbole, symbole, "Importé", devise);
    if (n <= 0) {
        QMessageBox::warning(this, "Importer des cours", m_bourse->derniereErreur());
        return;
    }
    rafraichir();
    if (const auto t = m_bourse->trouverSymbole(symbole))
        choisirTitre(t->id);
    emit donneesModifiees();
    emit message(QString("%1 cours importés pour %2").arg(n).arg(symbole));
}
