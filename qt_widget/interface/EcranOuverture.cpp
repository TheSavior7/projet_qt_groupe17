#include "EcranOuverture.h"

#include <QEasingCurve>
#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace {

// Les instants de la séquence, en secondes
const double CAPSULE_DEBUT = 0.0, CAPSULE_DUREE = 0.5;
const double LETTRES_DEBUT = 0.05, LETTRE_DUREE = 0.55, LETTRE_DECALAGE = 0.035;
const double PIED_DEBUT = 0.25, PIED_DUREE = 0.6;
const double BARRE_DEBUT = 0.45, PALIER_DUREE = 0.32;
const double PALIERS[3] = { 0.34, 0.71, 1.0 };   // deux arrêts, comme un vrai chargement, puis le plein
const double SORTIE_DEBUT = 1.55, SORTIE_DUREE = 0.32;
const double TROU_DEBUT = 1.85, TROU_DUREE = 0.75;

const QColor VOILE("#101014");
const QColor CAPSULE("#1D1E25");
const QColor LIME("#C7EE30");
const QColor BLANC("#F4F5F8");

const QString NOM = "Ca$hfl00d";
const QString PIED = "Comptes, budgets et bourse, en francs CFA";

// Avancement de 0 à 1 d'une étape qui commence à debut et dure duree
double avancee(double t, double debut, double duree)
{
    return std::clamp((t - debut) / duree, 0.0, 1.0);
}

double courbe(QEasingCurve::Type type, double x)
{
    return QEasingCurve(type).valueForProgress(x);
}

} // namespace

EcranOuverture::EcranOuverture(QWidget *parent, double instantFige)
    : QWidget(parent), m_fige(instantFige)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setGeometry(parent->rect());
    parent->installEventFilter(this);
    raise();

    m_minuterie = new QTimer(this);
    m_minuterie->setInterval(16);
    connect(m_minuterie, &QTimer::timeout, this, [this]() {
        update();
        if (instant() >= DUREE) {
            m_minuterie->stop();
            emit termine();
            deleteLater();
        }
    });
    if (m_fige < 0) {
        m_horloge.start();
        m_minuterie->start();
    }
}

double EcranOuverture::instant() const
{
    return m_fige >= 0 ? m_fige : m_horloge.elapsed() / 1000.0;
}

bool EcranOuverture::eventFilter(QObject *objet, QEvent *event)
{
    // Le voile suit la taille de la fenêtre
    if (objet == parent() && event->type() == QEvent::Resize)
        setGeometry(parentWidget()->rect());
    return QWidget::eventFilter(objet, event);
}

void EcranOuverture::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    dessiner(p, instant());
}

void EcranOuverture::dessiner(QPainter &p, double t) const
{
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    const QRectF zone = rect();
    const QPointF centre = zone.center();
    const QSizeF taille(340, 68);

    // 1. Le voile, percé à la forme de la capsule pendant la dernière étape
    const double trou = courbe(QEasingCurve::InOutQuint, avancee(t, TROU_DEBUT, TROU_DUREE));
    const double couverture = std::hypot(zone.width(), zone.height()) / taille.height() * 1.15;
    const double echelleTrou = 1.0 + (couverture - 1.0) * trou;
    QPainterPath voile;
    voile.addRect(zone);
    if (t >= TROU_DEBUT) {
        const QSizeF s = taille * (trou > 0 ? echelleTrou : 0.0);
        QPainterPath capsule;
        capsule.addRoundedRect(QRectF(centre - QPointF(s.width() / 2, s.height() / 2), s),
                               s.height() / 2, s.height() / 2);
        voile = voile.subtracted(capsule);
    }
    QColor couleurVoile = VOILE;
    couleurVoile.setAlphaF(1.0 - avancee(t, DUREE - 0.15, 0.15));
    p.fillPath(voile, couleurVoile);

    // 2. La capsule prend sa taille
    const double sortie = avancee(t, SORTIE_DEBUT + 0.15, SORTIE_DUREE);
    if (sortie >= 1.0)
        return;

    const double entree = courbe(QEasingCurve::OutQuint, avancee(t, CAPSULE_DEBUT, CAPSULE_DUREE));
    const double echelle = 0.86 + 0.14 * entree;
    const QSizeF s = taille * echelle;
    const QRectF capsule(centre - QPointF(s.width() / 2, s.height() / 2), s);
    QPainterPath formeCapsule;
    formeCapsule.addRoundedRect(capsule, capsule.height() / 2, capsule.height() / 2);
    p.save();
    p.setOpacity(entree * (1.0 - sortie));
    p.fillPath(formeCapsule, CAPSULE);

    // 3. La barre remplit la capsule en trois paliers
    double rempli = 0;
    for (int i = 0; i < 3; i++) {
        const double a = courbe(QEasingCurve::OutQuart, avancee(t, BARRE_DEBUT + i * PALIER_DUREE, PALIER_DUREE));
        const double depart = i == 0 ? 0.0 : PALIERS[i - 1];
        if (a > 0)
            rempli = depart + (PALIERS[i] - depart) * a;
    }
    const QRectF barre(capsule.left(), capsule.top(), capsule.width() * rempli, capsule.height());
    p.save();
    p.setClipPath(formeCapsule);
    p.fillRect(barre, LIME);
    p.restore();

    // 4. Le nom : chaque lettre glisse depuis la droite dans la capsule, puis remonte à la sortie
    QFont police("Outfit SemiBold");
    police.setPixelSize(30);
    police.setLetterSpacing(QFont::PercentageSpacing, 97);
    p.setFont(police);
    const QFontMetricsF mesure(police);
    const double largeurNom = mesure.horizontalAdvance(NOM);
    const double hauteurLigne = mesure.height();
    double x = centre.x() - largeurNom / 2;
    const double ligne = centre.y() + mesure.ascent() / 2 - mesure.descent() / 2;
    const double sortieLettres = courbe(QEasingCurve::InQuint, avancee(t, SORTIE_DEBUT, SORTIE_DUREE));
    QPainterPath bandeTexte;
    bandeTexte.addRect(QRectF(capsule.left(), centre.y() - hauteurLigne / 2 - 2, capsule.width(), hauteurLigne + 4));
    bandeTexte = bandeTexte.intersected(formeCapsule);

    for (int i = 0; i < NOM.size(); i++) {
        const QString lettre = NOM.mid(i, 1);
        const double l = mesure.horizontalAdvance(lettre);
        const double a = courbe(QEasingCurve::InOutQuint,
                                avancee(t, LETTRES_DEBUT + i * LETTRE_DECALAGE, LETTRE_DUREE));
        const double dx = (1.0 - a) * l;
        const double dy = -sortieLettres * hauteurLigne;
        const QPointF position(x + dx, ligne + dy);

        // Chaque lettre sort de sous son propre masque : rien ne dépasse de sa case
        QPainterPath caseLettre;
        caseLettre.addRect(QRectF(x, centre.y() - hauteurLigne / 2 - 2, l, hauteurLigne + 4));
        const QPainterPath bandeLettre = bandeTexte.intersected(caseLettre);

        // Blanc hors de la barre, encre sur la barre
        QPainterPath horsBarre = bandeLettre;
        QPainterPath dansBarre;
        dansBarre.addRect(barre);
        p.save();
        p.setClipPath(horsBarre.subtracted(dansBarre));
        p.setPen(BLANC);
        p.drawText(position, lettre);
        p.restore();
        p.save();
        p.setClipPath(bandeLettre.intersected(dansBarre));
        p.setPen(VOILE);
        p.drawText(position, lettre);
        p.restore();
        x += l;
    }
    p.restore();

    // 5. La phrase sous la capsule monte puis redescend
    const double pied = courbe(QEasingCurve::OutQuint, avancee(t, PIED_DEBUT, PIED_DUREE));
    const double piedSortie = courbe(QEasingCurve::InQuint, avancee(t, SORTIE_DEBUT, SORTIE_DUREE));
    QFont petite("Outfit");
    petite.setPixelSize(14);
    p.setFont(petite);
    QColor gris("#9A9CA8");
    gris.setAlphaF(pied * (1.0 - piedSortie));
    p.setPen(gris);
    const QRectF zonePied(zone.left(), capsule.bottom() + 22 + (1.0 - pied) * 14 + piedSortie * 14, zone.width(), 22);
    p.drawText(zonePied, Qt::AlignHCenter | Qt::AlignTop, PIED);
}
