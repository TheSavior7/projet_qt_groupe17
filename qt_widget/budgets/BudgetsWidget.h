#pragma once
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include <QWidget>

class QDateEdit;
class QLabel;
class QPushButton;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QTableWidget;

// Écran des budgets : B1 (créer), B2 (modifier), B3 (supprimer),
// B4 (consommation), B5 (dépassement de plafond).
class BudgetsWidget : public QWidget {
    Q_OBJECT
public:
    BudgetsWidget(GestionnaireBudgets *budgets, GestionnaireCategories *categories,
                  QWidget *parent = nullptr);

signals:
    void donneesModifiees();   // un budget a changé : le tableau de bord se met à jour

public slots:
    void rafraichir();             // à rappeler quand une transaction change
    void rafraichirCategories();   // relié à CategoriesWidget::categoriesChanged

private slots:
    void creer();
    void modifier();
    void supprimer();
    void surSelection();

private:
    Budget depuisFormulaire() const;
    int idSelectionne() const;
    void majBoutons();

    GestionnaireBudgets    *m_budgets;
    GestionnaireCategories *m_categories;
    QTableWidget   *m_table;
    QLabel         *m_vide;
    QLineEdit      *m_nom;
    QDoubleSpinBox *m_plafond;
    QDateEdit      *m_mois;
    QListWidget    *m_listeCategories;
    QLabel         *m_titreFormulaire;
    QPushButton    *m_boutonModifier;
    QPushButton    *m_boutonSupprimer;
};
