#include "CalendrierEcheances.h"
#include "Format.h"
#include "GestionnaireEcheances.h"
#include "Theme.h"

#include <QHBoxLayout>
#include <QHelpEvent>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QToolTip>
#include <QVBoxLayout>

// La grille du mois, dessinée à la main pour suivre le thème
class CalendrierEcheances::Grille : public QWidget
{
public:
    explicit Grille(QWidget *parent) : QWidget(parent)
    {
        setMouseTracking(true);
        setMinimumHeight(420);
    }

    QDate mois;
    QMap<QDate, QList<Echeance>> passages;

protected:
    QRectF caseDu(int index) const
    {
        const double entete = 28;
        const double l = width() / 7.0;
        const double h = (height() - entete) / 6.0;
        return QRectF((index % 7) * l, entete + (index / 7) * h, l, h).adjusted(3, 3, -3, -3);
    }

    // Le premier jour affiché est le lundi de la semaine du 1er
    QDate premierJour() const { return mois.addDays(1 - mois.dayOfWeek()); }

    int indexSous(const QPoint &point) const
    {
        for (int i = 0; i < 42; i++) {
            if (caseDu(i).contains(point))
                return i;
        }
        return -1;
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const int index = indexSous(event->pos());
        if (index != m_survol) {
            m_survol = index;
            update();
        }
    }

    void leaveEvent(QEvent *) override
    {
        m_survol = -1;
        update();
    }

    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::ToolTip) {
            auto *aide = static_cast<QHelpEvent *>(e);
            const int index = indexSous(aide->pos());
            const QDate jour = premierJour().addDays(index);
            if (index >= 0 && passages.contains(jour)) {
                QStringList lignes;
                lignes << Format::date(jour);
                for (const Echeance &ech : passages.value(jour))
                    lignes << ech.getDescription() + " : " + Format::montantSigne(ech.getMontant(), ech.getType());
                QToolTip::showText(aide->globalPos(), lignes.join("\n"), this);
            } else {
                QToolTip::hideText();
            }
            return true;
        }
        return QWidget::event(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        const Couleurs &c = Theme::couleurs();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLocale francais(QLocale::French);

        QFont petite = font();
        petite.setPixelSize(12);
        QFont moyenne = font();
        moyenne.setFamily("Outfit Medium");
        moyenne.setPixelSize(13);

        // Jours de la semaine
        p.setFont(petite);
        p.setPen(c.gris);
        const double l = width() / 7.0;
        for (int j = 0; j < 7; j++)
            p.drawText(QRectF(j * l + 10, 0, l - 20, 24), Qt::AlignLeft | Qt::AlignVCenter,
                       francais.dayName(j + 1, QLocale::ShortFormat));

        const QDate aujourdhui = QDate::currentDate();
        for (int i = 0; i < 42; i++) {
            const QDate jour = premierJour().addDays(i);
            const QRectF r = caseDu(i);
            const bool dansLeMois = jour.month() == mois.month();
            const bool estAujourdhui = jour == aujourdhui;

            QColor fond = dansLeMois ? c.surface : c.fond;
            if (i == m_survol && dansLeMois)
                fond = c.survol;
            p.setPen(QPen(estAujourdhui ? c.bleu : c.bordure, estAujourdhui ? 2 : 1));
            p.setBrush(fond);
            p.drawRoundedRect(r, 8, 8);

            p.setFont(moyenne);
            p.setPen(estAujourdhui ? c.bleu : (dansLeMois ? c.encre : c.gris));
            p.drawText(r.adjusted(10, 6, -10, 0), Qt::AlignLeft | Qt::AlignTop, QString::number(jour.day()));

            // Une pastille par échéance, deux au plus, puis le nombre des autres
            const QList<Echeance> liste = passages.value(jour);
            p.setFont(petite);
            const QFontMetricsF mesure(petite);
            for (int k = 0; k < liste.size() && k < 2; k++) {
                const Echeance &ech = liste[k];
                const bool entree = ech.getType() == TypeTransaction::Revenu;
                const QColor couleur = entree ? c.vert : c.rouge;
                const QRectF pastille(r.left() + 6, r.top() + 28 + k * 22, r.width() - 12, 19);
                QColor teinte = couleur;
                teinte.setAlphaF(Theme::estSombre() ? 0.22 : 0.12);
                p.setPen(Qt::NoPen);
                p.setBrush(teinte);
                p.drawRoundedRect(pastille, 5, 5);
                p.setPen(couleur);
                const QString texte = mesure.elidedText(ech.getDescription() + "  " +
                                                            (entree ? "+" : "-") + francais.toString(ech.getMontant(), 'f', 0),
                                                        Qt::ElideRight, pastille.width() - 12);
                p.drawText(pastille.adjusted(6, 0, -6, 0), Qt::AlignLeft | Qt::AlignVCenter, texte);
            }
            if (liste.size() > 2) {
                p.setPen(c.gris);
                p.drawText(QRectF(r.left() + 10, r.top() + 72, r.width() - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                           QString("et %1 autre%2").arg(liste.size() - 2).arg(liste.size() > 3 ? "s" : ""));
            }
        }
    }

private:
    int m_survol = -1;
};

CalendrierEcheances::CalendrierEcheances(GestionnaireEcheances *echeances, QWidget *parent)
    : QWidget(parent), m_echeances(echeances)
{
    const QDate aujourdhui = QDate::currentDate();
    m_mois = QDate(aujourdhui.year(), aujourdhui.month(), 1);

    auto *precedent = new QToolButton(this);
    auto *suivant = new QToolButton(this);
    precedent->setIcon(Theme::icone("gauche", Theme::couleurs().encre));
    suivant->setIcon(Theme::icone("droite", Theme::couleurs().encre));
    precedent->setToolTip("Mois précédent");
    suivant->setToolTip("Mois suivant");
    for (QToolButton *b : { precedent, suivant })
        b->setCursor(Qt::PointingHandCursor);
    connect(precedent, &QToolButton::clicked, this, [this]() { afficherMois(m_mois.addMonths(-1)); });
    connect(suivant, &QToolButton::clicked, this, [this]() { afficherMois(m_mois.addMonths(1)); });

    m_titre = Theme::texte("", "section", this);
    m_totaux = Theme::texte("", "etiquette", this);

    auto *entete = new QHBoxLayout;
    entete->setSpacing(6);
    entete->addWidget(precedent);
    entete->addWidget(m_titre);
    entete->addWidget(suivant);
    entete->addSpacing(12);
    entete->addWidget(m_totaux);
    entete->addStretch(1);

    m_grille = new Grille(this);

    auto *colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(0, 0, 0, 0);
    colonne->setSpacing(10);
    colonne->addLayout(entete);
    colonne->addWidget(m_grille, 1);

    rafraichir();
}

void CalendrierEcheances::afficherMois(const QDate &mois)
{
    m_mois = QDate(mois.year(), mois.month(), 1);
    rafraichir();
}

void CalendrierEcheances::rafraichir()
{
    // Chaque échéance active est déroulée sur les six semaines affichées
    const QDate debut = m_mois.addDays(1 - m_mois.dayOfWeek());
    const QDate fin = debut.addDays(41);
    QMap<QDate, QList<Echeance>> passages;
    double entrees = 0, sorties = 0;
    for (const Echeance &e : m_echeances->toutes()) {
        if (!e.estActive())
            continue;
        for (QDate d = e.getProchaineDate(); d.isValid() && d <= fin; d = e.dateSuivante(d)) {
            if (d < debut)
                continue;
            passages[d] << e;
            if (d.month() == m_mois.month() && d.year() == m_mois.year())
                (e.getType() == TypeTransaction::Revenu ? entrees : sorties) += e.getMontant();
        }
    }
    m_grille->mois = m_mois;
    m_grille->passages = passages;
    m_grille->update();

    QString titre = Format::mois(m_mois);
    titre[0] = titre[0].toUpper();
    m_titre->setText(titre);
    m_titre->setMinimumWidth(150);
    m_titre->setAlignment(Qt::AlignCenter);
    m_totaux->setText(QString("Prévu ce mois : %1 d'entrées, %2 de sorties")
                          .arg(Format::montant(entrees), Format::montant(sorties)));
}
