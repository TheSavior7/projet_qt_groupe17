#pragma once
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include <QWidget>

class QDateEdit;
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

public slots:
    void rafraichir();             // à rappeler quand une transaction change (Lot 2)
    void rafraichirCategories();   // à relier à CategoriesWidget::categoriesChanged

private slots:
    void creer();
    void modifier();
    void supprimer();
    void surSelection();

private:
    Budget depuisFormulaire() const;
    int idSelectionne() const;

    GestionnaireBudgets    *m_budgets;
    GestionnaireCategories *m_categories;
    QTableWidget   *m_table;
    QLineEdit      *m_nom;
    QDoubleSpinBox *m_plafond;
    QDateEdit      *m_debut;
    QDateEdit      *m_fin;
    QListWidget    *m_listeCategories;
};
