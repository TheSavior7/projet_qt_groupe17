#ifndef TABLEAUBORDWIDGET_H
#define TABLEAUBORDWIDGET_H

#include <QDate>
#include <QWidget>
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include "GestionnaireTransaction.h"
#include "GestionCompte.h"

class QLabel;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;

namespace QtCharts {
class QChartView;
}

// Écran d'accueil : patrimoine, bilan du mois choisi, dépenses par catégorie,
// évolution sur six mois, budgets et dernières transactions.
// Tout est relu dans la base à chaque rafraichir(), rien n'est gardé en double.
class TableauBordWidget : public QWidget
{
    Q_OBJECT

public:
    TableauBordWidget(GestionCompte *comptes, GestionnaireTransaction *transactions,
                      GestionnaireCategories *categories, GestionnaireBudgets *budgets,
                      QWidget *parent = nullptr);

signals:
    void demanderPage(int index);   // les boutons Tout voir et Gérer ouvrent un autre écran

public slots:
    void rafraichir();

private slots:
    void moisPrecedent();
    void moisSuivant();

private:
    QWidget *construireVide();
    QWidget *construireContenu();

    void majChiffres();
    void majDonut();
    void majBarres();
    void majBudgets();
    void majDernieres();

    double totalMois(const QDate &premierJour, TypeTransaction type, int categorieId = -1) const;

    GestionCompte *m_comptes;
    GestionnaireTransaction *m_transactions;
    GestionnaireCategories *m_categories;
    GestionnaireBudgets *m_budgets;

    QDate m_mois;   // premier jour du mois affiché

    QStackedWidget *m_pile;
    QLabel *m_libelleMois;
    QToolButton *m_boutonPrecedent;
    QToolButton *m_boutonSuivant;

    QLabel *m_patrimoine;
    QLabel *m_nombreComptes;
    QLabel *m_revenus;
    QLabel *m_depenses;
    QLabel *m_net;
    QLabel *m_depassements;
    QLabel *m_detailDepassements;

    QtCharts::QChartView *m_vueDonut;
    QLabel *m_centreDonut;
    QLabel *m_videDonut;
    QVBoxLayout *m_legendeDonut;
    QString m_texteCentre;

    QtCharts::QChartView *m_vueBarres;

    QVBoxLayout *m_listeBudgets;
    QVBoxLayout *m_listeDernieres;
};

#endif // TABLEAUBORDWIDGET_H
