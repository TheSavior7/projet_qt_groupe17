#ifndef ECHEANCESWIDGET_H
#define ECHEANCESWIDGET_H
#include <QWidget>
#include "GestionnaireEcheances.h"

class CalendrierEcheances;
class GestionCompte;
class QStackedWidget;
class GestionnaireCategories;
class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

// Écran des échéances : les transactions qui reviennent (loyer, salaire, abonnements),
// et les dépenses répétées que l'application propose d'en faire.
class EcheancesWidget : public QWidget
{
    Q_OBJECT
public:
    EcheancesWidget(GestionnaireEcheances *echeances, GestionCompte *comptes,
                    GestionnaireCategories *categories, QWidget *parent = nullptr);

signals:
    void donneesModifiees();          // des transactions ont pu être créées
    void message(const QString &texte);

public slots:
    void rafraichir();
    void nouvelle();

private slots:
    void modifier();
    void basculerActive();
    void supprimer();
    void majBoutons();

private:
    int idSelectionne() const;
    void enregistrer(const Echeance &e, bool creation);
    void majSuggestions();

    GestionnaireEcheances *m_echeances;
    GestionCompte *m_comptes;
    GestionnaireCategories *m_categories;

    QPushButton *m_boutonNouvelle;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonActive;
    QPushButton *m_boutonSupprimer;
    QTableWidget *m_table;
    QStackedWidget *m_vues = nullptr;
    CalendrierEcheances *m_calendrier = nullptr;
    QLabel *m_vide;
    QLabel *m_totalMensuel;
    QVBoxLayout *m_suggestions;
};

#endif // ECHEANCESWIDGET_H
