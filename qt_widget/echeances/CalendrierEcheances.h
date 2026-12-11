#ifndef CALENDRIERECHEANCES_H
#define CALENDRIERECHEANCES_H

#include "Echeance.h"
#include <QDate>
#include <QList>
#include <QMap>
#include <QWidget>

class GestionnaireEcheances;
class QLabel;
class QToolButton;

// Les échéances d'un mois sur une grille de calendrier : chaque jour montre ce qui tombera,
// en vert ce qui entre, en rouge ce qui sort. Le survol d'un jour en donne le détail.
class CalendrierEcheances : public QWidget
{
    Q_OBJECT

public:
    explicit CalendrierEcheances(GestionnaireEcheances *echeances, QWidget *parent = nullptr);

    void afficherMois(const QDate &mois);
    QDate mois() const { return m_mois; }

public slots:
    void rafraichir();

private:
    class Grille;
    GestionnaireEcheances *m_echeances;
    QDate m_mois;
    QLabel *m_titre;
    QLabel *m_totaux;
    Grille *m_grille;
};

#endif // CALENDRIERECHEANCES_H
