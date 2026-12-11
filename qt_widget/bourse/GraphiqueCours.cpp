#include "GraphiqueCours.h"
#include "Format.h"
#include "Theme.h"

#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace {

const double MARGE_DROITE = 70;   // place des prix
const double MARGE_BAS = 26;      // place des dates
const double MARGE_HAUT = 12;

// Écrit un prix avec le nombre de décimales qui convient à son ordre de grandeur
QString prix(double valeur)
{
    const int decimales = valeur >= 1000 ? 0 : (valeur >= 10 ? 2 : 4);
    return QLocale(QLocale::French).toString(valeur, 'f', decimales);
}

// Pas arrondi pour les graduations : 1, 2 ou 5 fois une puissance de dix
double pasRond(double etendue, int graduations)
{
    const double brut = etendue / graduations;
    const double puissance = std::pow(10.0, std::floor(std::log10(brut)));
    const double r = brut / puissance;
    const double facteur = r < 1.5 ? 1 : (r < 3.5 ? 2 : (r < 7.5 ? 5 : 10));
    return facteur * puissance;
}

} // namespace

GraphiqueCours::GraphiqueCours(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

QList<Bougie> GraphiqueCours::regrouper(const QList<Bougie> &jours, bool parMois)
{
    QList<Bougie> resultat;
    for (const Bougie &b : jours) {
        const QDate debut = parMois ? QDate(b.date.year(), b.date.month(), 1)
                                    : b.date.addDays(1 - b.date.dayOfWeek());
        if (!resultat.isEmpty() && resultat.last().date == debut) {
            Bougie &g = resultat.last();
            g.haut = std::max(g.haut, b.haut);
            g.bas = std::min(g.bas, b.bas);
            g.cloture = b.cloture;
            g.volume += b.volume;
        } else {
            Bougie g = b;
            g.date = debut;
            resultat << g;
        }
    }
    return resultat;
}

QList<double> GraphiqueCours::moyenneMobile(const QList<Bougie> &bougies, int longueur)
{
    QList<double> moyennes;
    double somme = 0;
    for (int i = 0; i < bougies.size(); i++) {
        somme += bougies[i].cloture;
        if (i >= longueur)
            somme -= bougies[i - longueur].cloture;
        moyennes << (i >= longueur - 1 ? somme / longueur : 0.0);   // 0 : pas encore assez de bougies
    }
    return moyennes;
}

void GraphiqueCours::definir(const QList<Bougie> &cours, int jours, const QString &devise)
{
    m_devise = devise;
    QList<Bougie> retenues;
    if (jours > 0 && !cours.isEmpty()) {
        const QDate limite = cours.last().date.addDays(-jours);
        for (const Bougie &b : cours) {
            if (b.date > limite)
                retenues << b;
        }
    } else {
        retenues = cours;
    }

    // Au-delà d'un an, une bougie par jour devient illisible : on passe à la semaine
    const bool semaine = jours == 0 || jours > 400;
    m_unite = semaine ? "semaine" : "jour";
    m_bougies = semaine ? regrouper(retenues, false) : retenues;

    // Les moyennes se calculent sur tout l'historique disponible pour démarrer dès la première bougie
    QList<Bougie> historique = semaine ? regrouper(cours, false) : cours;
    const int decalage = historique.size() - m_bougies.size();
    const QList<double> mm20 = moyenneMobile(historique, 20);
    const QList<double> mm50 = moyenneMobile(historique, 50);
    m_mm20 = mm20.mid(decalage);
    m_mm50 = mm50.mid(decalage);
    m_survol = -1;
    update();
}

void GraphiqueCours::definirPrixRevient(double valeur)
{
    m_prixRevient = valeur;
    update();
}

void GraphiqueCours::afficherMoyennes(bool oui)
{
    m_moyennes = oui;
    update();
}

void GraphiqueCours::forcerSurvol(int index)
{
    m_survolForce = index;
    update();
}

QRectF GraphiqueCours::zonePrix() const
{
    const double hauteur = height() - MARGE_BAS - MARGE_HAUT;
    return QRectF(0, MARGE_HAUT, width() - MARGE_DROITE, hauteur * 0.80);
}

QRectF GraphiqueCours::zoneVolume() const
{
    const QRectF prix = zonePrix();
    const double bas = height() - MARGE_BAS;
    return QRectF(0, prix.bottom() + 8, prix.width(), bas - prix.bottom() - 8);
}

double GraphiqueCours::largeurBougie() const
{
    return m_bougies.isEmpty() ? 1 : zonePrix().width() / m_bougies.size();
}

int GraphiqueCours::indexSous(double x) const
{
    if (m_bougies.isEmpty() || x < 0 || x > zonePrix().width())
        return -1;
    return std::min(static_cast<int>(x / largeurBougie()), static_cast<int>(m_bougies.size()) - 1);
}

void GraphiqueCours::mouseMoveEvent(QMouseEvent *event)
{
    const int index = indexSous(event->pos().x());
    if (index != m_survol) {
        m_survol = index;
        update();
    }
}

void GraphiqueCours::leaveEvent(QEvent *)
{
    m_survol = -1;
    update();
}

void GraphiqueCours::paintEvent(QPaintEvent *)
{
    const Couleurs &c = Theme::couleurs();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    if (m_bougies.isEmpty()) {
        p.setPen(c.gris);
        p.drawText(rect(), Qt::AlignCenter, "Aucun cours pour ce titre.");
        return;
    }

    const QRectF zp = zonePrix();
    const QRectF zv = zoneVolume();
    const double l = largeurBougie();

    // Étendue des prix, moyennes et prix de revient compris, avec un peu d'air
    double bas = m_bougies.first().bas, haut = m_bougies.first().haut, volumeMax = 0;
    for (int i = 0; i < m_bougies.size(); i++) {
        bas = std::min(bas, m_bougies[i].bas);
        haut = std::max(haut, m_bougies[i].haut);
        volumeMax = std::max(volumeMax, m_bougies[i].volume);
        if (m_moyennes) {
            for (double m : { m_mm20.value(i), m_mm50.value(i) }) {
                if (m > 0) {
                    bas = std::min(bas, m);
                    haut = std::max(haut, m);
                }
            }
        }
    }
    if (m_prixRevient > 0) {
        bas = std::min(bas, m_prixRevient);
        haut = std::max(haut, m_prixRevient);
    }
    const double air = (haut - bas) * 0.06 + 1e-9;
    bas -= air;
    haut += air;
    auto y = [&](double valeur) { return zp.bottom() - (valeur - bas) / (haut - bas) * zp.height(); };
    auto x = [&](int i) { return (i + 0.5) * l; };

    // Graduations des prix, à droite
    QFont petite = font();
    petite.setPixelSize(11);
    p.setFont(petite);
    const double pas = pasRond(haut - bas, 5);
    QColor grille = c.bordure;
    for (double v = std::ceil(bas / pas) * pas; v <= haut; v += pas) {
        p.setPen(QPen(grille, 1));
        p.drawLine(QPointF(0, y(v)), QPointF(zp.right(), y(v)));
        p.setPen(c.gris);
        p.drawText(QRectF(zp.right() + 8, y(v) - 8, MARGE_DROITE - 8, 16), Qt::AlignLeft | Qt::AlignVCenter, prix(v));
    }

    // Dates en bas : environ une étiquette tous les 110 pixels
    const int tous = std::max(1, static_cast<int>(std::ceil(110.0 / l)));
    const bool longue = m_bougies.last().date.toJulianDay() - m_bougies.first().date.toJulianDay() > 300;
    p.setPen(c.gris);
    for (int i = tous / 2; i < m_bougies.size(); i += tous) {
        const QString texte = QLocale(QLocale::French).toString(m_bougies[i].date, longue ? "MMM yyyy" : "d MMM");
        p.drawText(QRectF(x(i) - 50, height() - MARGE_BAS + 6, 100, 16), Qt::AlignCenter, texte);
    }

    // Volumes, discrets
    if (volumeMax > 0) {
        for (int i = 0; i < m_bougies.size(); i++) {
            const Bougie &b = m_bougies[i];
            QColor couleur = b.cloture >= b.ouverture ? c.vert : c.rouge;
            couleur.setAlphaF(0.28);
            const double h = b.volume / volumeMax * zv.height();
            p.fillRect(QRectF(x(i) - l * 0.35, zv.bottom() - h, std::max(1.0, l * 0.7), h), couleur);
        }
    }

    // Bougies : la mèche va du plus bas au plus haut, le corps de l'ouverture à la clôture
    for (int i = 0; i < m_bougies.size(); i++) {
        const Bougie &b = m_bougies[i];
        const QColor couleur = b.cloture >= b.ouverture ? c.vert : c.rouge;
        p.setPen(QPen(couleur, 1));
        p.drawLine(QPointF(x(i), y(b.haut)), QPointF(x(i), y(b.bas)));
        const double corpsHaut = y(std::max(b.ouverture, b.cloture));
        const double corpsBas = y(std::min(b.ouverture, b.cloture));
        const double largeur = std::max(1.0, l * 0.62);
        p.fillRect(QRectF(x(i) - largeur / 2, corpsHaut, largeur, std::max(1.0, corpsBas - corpsHaut)), couleur);
    }

    // Moyennes mobiles
    if (m_moyennes) {
        struct Ligne { const QList<double> *valeurs; QColor couleur; };
        for (const Ligne &ligne : { Ligne{ &m_mm20, c.bleu }, Ligne{ &m_mm50, c.gris } }) {
            QPainterPath chemin;
            bool commence = false;
            for (int i = 0; i < m_bougies.size(); i++) {
                const double v = ligne.valeurs->value(i);
                if (v <= 0)
                    continue;
                if (!commence) {
                    chemin.moveTo(x(i), y(v));
                    commence = true;
                } else {
                    chemin.lineTo(x(i), y(v));
                }
            }
            p.setPen(QPen(ligne.couleur, 1.6));
            p.setBrush(Qt::NoBrush);
            p.drawPath(chemin);
        }
    }

    // Prix de revient : en pointillé, avec son étiquette à droite
    if (m_prixRevient > 0) {
        QPen pointille(c.encre, 1.2, Qt::DashLine);
        p.setPen(pointille);
        p.drawLine(QPointF(0, y(m_prixRevient)), QPointF(zp.right(), y(m_prixRevient)));
        const QRectF etiquette(zp.right() + 2, y(m_prixRevient) - 9, MARGE_DROITE - 4, 18);
        p.setPen(Qt::NoPen);
        p.setBrush(c.encre);
        p.drawRoundedRect(etiquette, 4, 4);
        p.setPen(c.fond);
        p.drawText(etiquette, Qt::AlignCenter, prix(m_prixRevient));
    }

    // Dernier cours, toujours lisible à droite
    {
        const Bougie &d = m_bougies.last();
        const QColor couleur = d.cloture >= d.ouverture ? c.vert : c.rouge;
        const QRectF etiquette(zp.right() + 2, y(d.cloture) - 9, MARGE_DROITE - 4, 18);
        p.setPen(Qt::NoPen);
        p.setBrush(couleur);
        p.drawRoundedRect(etiquette, 4, 4);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(etiquette, Qt::AlignCenter, prix(d.cloture));
    }

    // Réticule et détail de la bougie survolée
    const int s = m_survolForce >= 0 ? std::min(m_survolForce, static_cast<int>(m_bougies.size()) - 1) : m_survol;
    if (s >= 0) {
        const Bougie &b = m_bougies[s];
        QColor reticule = c.gris;
        reticule.setAlphaF(0.7);
        p.setPen(QPen(reticule, 1, Qt::DashLine));
        p.drawLine(QPointF(x(s), zp.top()), QPointF(x(s), zv.bottom()));
        p.drawLine(QPointF(0, y(b.cloture)), QPointF(zp.right(), y(b.cloture)));

        const double variation = b.ouverture > 0 ? (b.cloture - b.ouverture) / b.ouverture * 100 : 0;
        const QString date = m_unite == "semaine"
            ? "Semaine du " + QLocale(QLocale::French).toString(b.date, "d MMMM yyyy")
            : QLocale(QLocale::French).toString(b.date, "dddd d MMMM yyyy");
        const QStringList lignes = {
            date,
            QString("Ouverture  %1    Clôture  %2").arg(prix(b.ouverture), prix(b.cloture)),
            QString("Plus haut  %1    Plus bas  %2").arg(prix(b.haut), prix(b.bas)),
            QString("Variation  %1%2 %").arg(variation >= 0 ? "+" : "").arg(QLocale(QLocale::French).toString(variation, 'f', 2)),
        };
        QFont normale = font();
        normale.setPixelSize(12);
        p.setFont(normale);
        const QFontMetricsF mesure(normale);
        double largeur = 0;
        for (const QString &t : lignes)
            largeur = std::max(largeur, mesure.horizontalAdvance(t));
        QRectF cadre(0, 0, largeur + 24, lignes.size() * 18 + 16);
        // Le cadre se met du côté opposé à la souris pour ne pas cacher la bougie
        cadre.moveTopLeft(QPointF(x(s) < zp.width() / 2 ? zp.right() - cadre.width() - 8 : 8, zp.top() + 4));
        p.setPen(QPen(c.bordure, 1));
        p.setBrush(c.surface);
        p.drawRoundedRect(cadre, 8, 8);
        for (int i = 0; i < lignes.size(); i++) {
            p.setPen(i == 0 ? c.encre : (i == 3 ? (variation >= 0 ? c.vert : c.rouge) : c.gris));
            p.drawText(QPointF(cadre.left() + 12, cadre.top() + 22 + i * 18), lignes[i]);
        }
    }
}
