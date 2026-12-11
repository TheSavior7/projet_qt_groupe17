#ifndef GRAPHIQUECOURS_H
#define GRAPHIQUECOURS_H

#include "Titre.h"
#include <QList>
#include <QWidget>

// Graphique en chandeliers : une bougie par jour (ou par semaine sur les longues périodes),
// les volumes dessous, deux moyennes mobiles et la ligne du prix de revient.
// Le survol affiche un réticule et le détail de la bougie sous la souris.
class GraphiqueCours : public QWidget
{
    Q_OBJECT

public:
    explicit GraphiqueCours(QWidget *parent = nullptr);

    // jours : nombre de jours calendaires montrés, 0 pour tout l'historique
    void definir(const QList<Bougie> &cours, int jours, const QString &devise);
    void definirPrixRevient(double prix);     // 0 pour ne pas tracer la ligne
    void afficherMoyennes(bool oui);
    void forcerSurvol(int index);             // pour les captures : fige le réticule sur une bougie

    // Regroupe des bougies journalières par semaine (lundi) ou par mois
    static QList<Bougie> regrouper(const QList<Bougie> &jours, bool parMois);
    static QList<double> moyenneMobile(const QList<Bougie> &bougies, int longueur);

    QSize minimumSizeHint() const override { return QSize(420, 280); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF zonePrix() const;
    QRectF zoneVolume() const;
    double largeurBougie() const;
    int indexSous(double x) const;

    QList<Bougie> m_bougies;
    QList<double> m_mm20;
    QList<double> m_mm50;
    QString m_devise;
    QString m_unite;   // "jour" ou "semaine"
    double m_prixRevient = 0;
    bool m_moyennes = true;
    int m_survol = -1;
    int m_survolForce = -1;
};

#endif // GRAPHIQUECOURS_H
