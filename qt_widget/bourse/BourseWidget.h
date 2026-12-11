#ifndef BOURSEWIDGET_H
#define BOURSEWIDGET_H

#include <QWidget>
#include "GestionnaireBourse.h"

class GraphiqueCours;
class QButtonGroup;
class QCheckBox;
class QLabel;
class QPushButton;
class QTableWidget;

// Écran Bourse : les titres disponibles et leur graphique en chandeliers,
// puis le portefeuille valorisé en F CFA au dernier cours connu.
class BourseWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BourseWidget(GestionnaireBourse *bourse, QWidget *parent = nullptr);

    void choisirTitre(int titreId);
    void choisirPeriode(int jours);
    GraphiqueCours *graphique() const { return m_graphique; }

signals:
    void message(const QString &texte);
    void donneesModifiees();

public slots:
    void rafraichir();

private slots:
    void nouvellePosition();
    void modifierPosition();
    void supprimerPosition();
    void importerCours();
    void majGraphique();
    void majBoutons();

private:
    QWidget *construireCartes();
    QWidget *construireMarche();
    QWidget *construirePortefeuille();
    void majTitres();
    void majPortefeuille();
    int titreSelectionne() const;
    int positionSelectionnee() const;

    GestionnaireBourse *m_bourse;
    int m_jours = 365;

    QLabel *m_valeur;
    QLabel *m_plusValue;
    QLabel *m_detailPlusValue;
    QLabel *m_dateCours;
    QLabel *m_detailCours;

    QTableWidget *m_titres;
    QLabel *m_nomTitre;
    QLabel *m_detailTitre;
    QButtonGroup *m_periodes;
    QCheckBox *m_moyennes;
    GraphiqueCours *m_graphique;

    QTableWidget *m_positions;
    QLabel *m_videPositions;
    QPushButton *m_boutonNouvelle;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSupprimer;
};

#endif // BOURSEWIDGET_H
