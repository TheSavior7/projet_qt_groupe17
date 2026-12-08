#ifndef OBJECTIFSWIDGET_H
#define OBJECTIFSWIDGET_H
#include <QWidget>
#include "GestionnaireObjectifs.h"

class GestionCompte;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

// Écran des objectifs d'épargne : la liste des objectifs suivis sur un compte,
// et un simulateur qui projette une épargne placée en tenant compte de l'inflation.
class ObjectifsWidget : public QWidget
{
    Q_OBJECT
public:
    ObjectifsWidget(GestionnaireObjectifs *objectifs, GestionCompte *comptes, QWidget *parent = nullptr);

signals:
    void message(const QString &texte);

public slots:
    void rafraichir();

private slots:
    void nouveau();
    void modifier();
    void supprimer();
    void majBoutons();
    void simuler();

private:
    int idSelectionne() const;
    QWidget *construireSimulateur();

    GestionnaireObjectifs *m_objectifs;
    GestionCompte *m_comptes;

    QPushButton *m_boutonNouveau;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSupprimer;
    QTableWidget *m_table;
    QLabel *m_vide;

    QDoubleSpinBox *m_capital;
    QDoubleSpinBox *m_versement;
    QDoubleSpinBox *m_rendement;
    QDoubleSpinBox *m_inflation;
    QSpinBox *m_duree;
    QLabel *m_valeurNominale;
    QLabel *m_valeurReelle;
    QLabel *m_totalVerse;
    QLabel *m_rendementReel;
};

#endif // OBJECTIFSWIDGET_H
