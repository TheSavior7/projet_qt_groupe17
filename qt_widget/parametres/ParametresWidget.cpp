#include "ParametresWidget.h"
#include "BaseDeDonnees.h"
#include "Theme.h"

#include <QCheckBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <functional>

// Une carte de thème : une miniature de l'application dans ses couleurs, son nom et sa phrase.
// Comme les thèmes de Windows : un clic l'applique tout de suite.
class ApercuTheme : public QWidget
{
public:
    ApercuTheme(const DefinitionTheme &theme, QWidget *parent)
        : QWidget(parent), m_theme(theme)
    {
        setFixedSize(224, 212);
        setCursor(Qt::PointingHandCursor);
        setToolTip(theme.phrase);
        setAttribute(Qt::WA_Hover);
    }

    QString id() const { return m_theme.id; }
    std::function<void(const QString &)> auClic;

protected:
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && rect().contains(event->pos()) && auClic)
            auClic(m_theme.id);
    }
    void enterEvent(QEvent *) override { update(); }
    void leaveEvent(QEvent *) override { update(); }

    void paintEvent(QPaintEvent *) override
    {
        const Couleurs &ici = Theme::couleurs();       // les couleurs de l'écran autour
        const Couleurs &t = m_theme.couleurs;          // celles du thème montré
        const bool choisi = Theme::themeActuel() == m_theme.id;
        const bool survol = underMouse();

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // Cadre de la carte : l'accent quand le thème est actif, le gris au survol
        const QRectF cadre = QRectF(rect()).adjusted(1, 1, -1, -1);
        p.setPen(QPen(choisi ? ici.bleu : (survol ? ici.gris : ici.bordure), choisi ? 2 : 1));
        p.setBrush(ici.surface);
        p.drawRoundedRect(cadre, 14, 14);

        // La miniature : fond, barre latérale, carte du patrimoine, deux cartes, un bouton
        const QRectF ecran(12, 12, width() - 24, 128);
        QPainterPath forme;
        forme.addRoundedRect(ecran, 9, 9);
        p.save();
        p.setClipPath(forme);
        p.fillRect(ecran, t.fond);
        const QRectF barre(ecran.left(), ecran.top(), 46, ecran.height());
        p.fillRect(barre, t.surface);
        p.fillRect(QRectF(barre.right() - 1, barre.top(), 1, barre.height()), t.bordure);
        p.setPen(Qt::NoPen);
        p.setBrush(t.encre);
        p.drawRoundedRect(QRectF(barre.left() + 8, barre.top() + 10, 28, 5), 2, 2);
        for (int i = 0; i < 5; i++) {
            const QRectF ligne(barre.left() + 8, barre.top() + 26 + i * 13, i == 0 ? 30 : 24, 5);
            if (i == 0) {
                QColor pale = t.bleu;
                pale.setAlphaF(0.18);
                p.setBrush(pale);
                p.drawRoundedRect(ligne.adjusted(-3, -3, 3, 3), 3, 3);
                p.setBrush(t.bleu);
            } else {
                p.setBrush(t.gris);
            }
            p.drawRoundedRect(ligne, 2, 2);
        }

        const double x0 = barre.right() + 10;
        p.setBrush(t.encre);
        p.drawRoundedRect(QRectF(x0, ecran.top() + 10, 60, 7), 2, 2);
        // Bouton principal en haut à droite
        p.setBrush(t.bleu);
        p.drawRoundedRect(QRectF(ecran.right() - 46, ecran.top() + 8, 36, 12), 4, 4);

        // Carte du patrimoine
        const QRectF lime(x0, ecran.top() + 28, 72, 50);
        p.setBrush(t.lime);
        p.drawRoundedRect(lime, 6, 6);
        p.setBrush(t.surLime);
        p.drawRoundedRect(QRectF(lime.left() + 7, lime.top() + 9, 30, 4), 2, 2);
        p.drawRoundedRect(QRectF(lime.left() + 7, lime.top() + 22, 50, 9), 2, 2);

        // Deux cartes blanches avec un chiffre vert et un rouge
        for (int i = 0; i < 2; i++) {
            const QRectF c(lime.right() + 8, ecran.top() + 28 + i * 27, ecran.right() - lime.right() - 18, 22);
            p.setPen(QPen(t.bordure, 1));
            p.setBrush(t.surface);
            p.drawRoundedRect(c, 5, 5);
            p.setPen(Qt::NoPen);
            p.setBrush(i == 0 ? t.vert : t.rouge);
            p.drawRoundedRect(QRectF(c.left() + 6, c.top() + 8, 26, 6), 2, 2);
        }
        // Une courbe
        const QRectF bas(x0, ecran.top() + 86, ecran.right() - x0 - 10, 34);
        p.setPen(QPen(t.bordure, 1));
        p.setBrush(t.surface);
        p.drawRoundedRect(bas, 5, 5);
        QPainterPath courbe;
        courbe.moveTo(bas.left() + 8, bas.bottom() - 8);
        courbe.cubicTo(bas.left() + 40, bas.bottom() - 10, bas.center().x(), bas.top() + 14, bas.right() - 8, bas.top() + 7);
        p.setPen(QPen(t.bleu, 2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(courbe);
        p.restore();

        p.setPen(QPen(ici.bordure, 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(ecran, 9, 9);

        // Nom et phrase
        QFont nom = font();
        nom.setFamily("Outfit SemiBold");
        nom.setPixelSize(15);
        p.setFont(nom);
        p.setPen(ici.encre);
        p.drawText(QRectF(14, 150, width() - 28, 22), Qt::AlignLeft | Qt::AlignVCenter, m_theme.nom);
        if (choisi) {
            const QRectF pastille(width() - 74, 152, 60, 18);
            p.setPen(Qt::NoPen);
            p.setBrush(ici.bleu);
            p.drawRoundedRect(pastille, 9, 9);
            QFont petite = font();
            petite.setFamily("Outfit Medium");
            petite.setPixelSize(11);
            p.setFont(petite);
            p.setPen(ici.surAccent);
            p.drawText(pastille, Qt::AlignCenter, "Actif");
        }
        QFont phrase = font();
        phrase.setPixelSize(12);
        p.setFont(phrase);
        p.setPen(ici.gris);
        p.drawText(QRectF(14, 172, width() - 28, 32), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                   m_theme.phrase + (m_theme.sombre ? ", sombre." : ", clair."));
    }

private:
    DefinitionTheme m_theme;
};

namespace {

QFrame *ligneAction(const QString &icone, const QString &titre, const QString &phrase, QPushButton *bouton, QWidget *parent)
{
    auto *carte = new QFrame(parent);
    carte->setProperty("role", "carte");
    auto *h = new QHBoxLayout(carte);
    h->setContentsMargins(20, 16, 20, 16);
    h->setSpacing(16);
    auto *image = new QLabel(carte);
    image->setPixmap(Theme::icone(icone, Theme::couleurs().gris).pixmap(22, 22));
    image->setObjectName("icone-" + icone);
    h->addWidget(image, 0, Qt::AlignTop);
    auto *textes = new QVBoxLayout;
    textes->setSpacing(2);
    textes->addWidget(Theme::texte(titre, "etiquetteForte", carte));
    auto *detail = Theme::texte(phrase, "etiquette", carte);
    detail->setWordWrap(true);
    textes->addWidget(detail);
    h->addLayout(textes, 1);
    bouton->setParent(carte);
    bouton->setCursor(Qt::PointingHandCursor);
    h->addWidget(bouton, 0, Qt::AlignVCenter);
    return carte;
}

} // namespace

ParametresWidget::ParametresWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *segments = new QHBoxLayout;
    segments->setSpacing(0);
    const QStringList noms = { "Personnalisation", "Données", "À propos" };
    for (int i = 0; i < noms.size(); i++) {
        auto *b = new QPushButton(noms[i], this);
        b->setProperty("role", "segment");
        if (i == 0)
            b->setProperty("position", "debut");
        if (i == noms.size() - 1)
            b->setProperty("position", "fin");
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, this, [this, i]() { afficherOnglet(i); });
        segments->addWidget(b);
        m_boutonsOnglets << b;
    }
    segments->addStretch(1);

    m_onglets = new QStackedWidget(this);
    m_onglets->addWidget(construirePersonnalisation());
    m_onglets->addWidget(construireDonnees());
    m_onglets->addWidget(construireAPropos());

    auto *contenu = new QWidget;
    auto *colonne = new QVBoxLayout(contenu);
    colonne->setContentsMargins(36, 32, 36, 28);
    colonne->setSpacing(20);
    colonne->addWidget(Theme::enTete("Paramètres", "L'apparence de l'application et la sécurité de vos données.", nullptr, contenu));
    colonne->addLayout(segments);
    colonne->addWidget(m_onglets, 1);

    auto *defilement = new QScrollArea(this);
    defilement->setWidgetResizable(true);
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setWidget(contenu);
    auto *page = new QVBoxLayout(this);
    page->setContentsMargins(0, 0, 0, 0);
    page->addWidget(defilement);

    afficherOnglet(0);
}

QWidget *ParametresWidget::construirePersonnalisation()
{
    auto *onglet = new QWidget(this);
    auto *v = new QVBoxLayout(onglet);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(14);
    v->addWidget(Theme::texte("Thème", "section", onglet));
    auto *phrase = Theme::texte("Sept thèmes, clairs ou sombres. Le choix est appliqué tout de suite et retenu "
                                "au prochain lancement.", "sousTitre", onglet);
    phrase->setWordWrap(true);
    v->addWidget(phrase);

    auto *grille = new QGridLayout;
    grille->setHorizontalSpacing(16);
    grille->setVerticalSpacing(16);
    const QList<DefinitionTheme> &themes = Theme::themes();
    for (int i = 0; i < themes.size(); i++) {
        auto *apercu = new ApercuTheme(themes[i], onglet);
        apercu->setObjectName("theme-" + themes[i].id);
        apercu->auClic = [this](const QString &id) { emit themeChoisi(id); };
        grille->addWidget(apercu, i / 4, i % 4);
        m_apercus << apercu;
    }
    grille->setColumnStretch(4, 1);
    v->addLayout(grille);

    v->addSpacing(8);
    v->addWidget(Theme::texte("Mouvement", "section", onglet));
    m_animations = new QCheckBox("Animer l'ouverture de l'application et le passage d'un écran à l'autre", onglet);
    m_animations->setChecked(Theme::animations());
    m_animations->setCursor(Qt::PointingHandCursor);
    connect(m_animations, &QCheckBox::toggled, this, [](bool oui) { Theme::activerAnimations(oui); });
    v->addWidget(m_animations);
    v->addStretch(1);
    return onglet;
}

QWidget *ParametresWidget::construireDonnees()
{
    auto *onglet = new QWidget(this);
    auto *v = new QVBoxLayout(onglet);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);

    auto *sauver = new QPushButton("Sauvegarder");
    connect(sauver, &QPushButton::clicked, this, &ParametresWidget::demanderSauvegarde);
    v->addWidget(ligneAction("sauvegarder", "Sauvegarder les données",
                             "Une copie complète de la base dans le fichier de votre choix, sur une clé USB par exemple.",
                             sauver, onglet));

    auto *restaurer = new QPushButton("Restaurer");
    connect(restaurer, &QPushButton::clicked, this, &ParametresWidget::demanderRestauration);
    v->addWidget(ligneAction("restaurer", "Restaurer une sauvegarde",
                             "Remplace les données actuelles par celles d'une sauvegarde. Les données actuelles "
                             "sont d'abord copiées dans le dossier des sauvegardes automatiques.",
                             restaurer, onglet));

    m_boutonExemple = new QPushButton("Charger l'exemple");
    connect(m_boutonExemple, &QPushButton::clicked, this, &ParametresWidget::demanderExemple);
    v->addWidget(ligneAction("exemple", "Données d'exemple",
                             "Six mois de comptes, de transactions, de budgets et trois placements, pour découvrir "
                             "l'application. Possible seulement quand la base est vide.",
                             m_boutonExemple, onglet));

    auto *effacer = new QPushButton("Réinitialiser");
    effacer->setProperty("role", "danger");
    connect(effacer, &QPushButton::clicked, this, &ParametresWidget::demanderReinitialisation);
    v->addWidget(ligneAction("reinitialiser", "Réinitialiser les données",
                             "Efface les comptes, les transactions, les budgets, les échéances, les objectifs et "
                             "les positions. Les catégories par défaut sont remises.",
                             effacer, onglet));

    auto *ouvrir = new QPushButton("Ouvrir le dossier");
    connect(ouvrir, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(BaseDeDonnees::instance().chemin()).absolutePath()));
    });
    QFrame *emplacement = ligneAction("info", "Emplacement de la base", "", ouvrir, onglet);
    m_emplacement = emplacement->findChildren<QLabel *>().last();
    m_emplacement->setTextInteractionFlags(Qt::TextSelectableByMouse);
    v->addWidget(emplacement);
    v->addStretch(1);
    return onglet;
}

QWidget *ParametresWidget::construireAPropos()
{
    auto *onglet = new QWidget(this);
    auto *v = new QVBoxLayout(onglet);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);

    auto *carte = new QFrame(onglet);
    carte->setProperty("role", "carte");
    auto *c = new QVBoxLayout(carte);
    c->setContentsMargins(24, 22, 24, 22);
    c->setSpacing(10);
    auto *nom = new QLabel("Ca$hfl00d", carte);
    nom->setObjectName("marque");
    c->addWidget(nom);
    auto *phrase = Theme::texte("Application de gestion de budget personnel en F CFA : comptes, transactions, "
                                "catégories, budgets, échéances, objectifs d'épargne et bourse.", "sousTitre", carte);
    phrase->setWordWrap(true);
    c->addWidget(phrase);

    auto *grille = new QGridLayout;
    grille->setHorizontalSpacing(24);
    grille->setVerticalSpacing(8);
    const QList<QPair<QString, QString>> lignes = {
        { "Version", "2.0, décembre 2026" },
        { "Projet", "C++ avec Qt Widgets et SQLite, groupe 17" },
        { "Établissement", "IFRI" },
        { "Encadrant", "Armand ACCROMBESSI" },
        { "Équipe", "Duvalier SEWADE, Ménélick TOSSOU, Barakaath OLUFADE, Armel HOUESSOU" },
        { "Qt", QString("%1 à l'exécution, compilé avec %2").arg(qVersion(), QT_VERSION_STR) },
        { "Cours de bourse", "Relevés journaliers fournis avec l'application, de janvier 2019 à octobre 2026" },
        { "Police", "Outfit, sous licence SIL Open Font" },
    };
    for (int i = 0; i < lignes.size(); i++) {
        grille->addWidget(Theme::texte(lignes[i].first, "etiquette", carte), i, 0, Qt::AlignTop);
        auto *valeur = Theme::texte(lignes[i].second, "etiquetteForte", carte);
        valeur->setWordWrap(true);
        grille->addWidget(valeur, i, 1);
    }
    grille->setColumnStretch(1, 1);
    c->addLayout(grille);
    v->addWidget(carte);
    v->addStretch(1);
    return onglet;
}

void ParametresWidget::afficherOnglet(int index)
{
    if (index < 0 || index >= m_onglets->count())
        return;
    m_onglets->setCurrentIndex(index);
    m_boutonsOnglets[index]->setChecked(true);
    rafraichir();
}

void ParametresWidget::rafraichir()
{
    for (ApercuTheme *a : m_apercus)
        a->update();
    m_animations->setChecked(Theme::animations());
    const bool vide = BaseDeDonnees::instance().estVide();
    m_boutonExemple->setEnabled(vide);
    m_boutonExemple->setToolTip(vide ? QString() : "La base contient déjà des données : réinitialisez-la d'abord.");
    m_emplacement->setText(QDir::toNativeSeparators(BaseDeDonnees::instance().chemin()));
    for (QLabel *image : findChildren<QLabel *>()) {
        if (image->objectName().startsWith("icone-"))
            image->setPixmap(Theme::icone(image->objectName().mid(6), Theme::couleurs().gris).pixmap(22, 22));
    }
}
