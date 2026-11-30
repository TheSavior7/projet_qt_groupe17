#pragma once
#include "GestionnaireCategories.h"
#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Écran des catégories : K1 (créer), K2 (modifier), K3 (supprimer),
// K4 (liste), K5 (total sur une période).
class CategoriesWidget : public QWidget {
    Q_OBJECT
public:
    explicit CategoriesWidget(GestionnaireCategories *gestion, QWidget *parent = nullptr);

signals:
    void categoriesChanged();   // à relier à BudgetsWidget::rafraichirCategories

public slots:
    void rafraichir();

private slots:
    void choisirCouleur();
    void ajouter();
    void modifier();
    void supprimer();
    void surSelection();
    void calculerTotal();

private:
    Categorie depuisFormulaire() const;
    int idSelectionne() const;
    void majBoutonCouleur();

    GestionnaireCategories *m_gestion;
    QTableWidget *m_table;
    QLineEdit    *m_nom;
    QComboBox    *m_type;
    QPushButton  *m_boutonCouleur;
    QString       m_couleur = "#3498db";
    QDateEdit    *m_debut;
    QDateEdit    *m_fin;
    QLabel       *m_total;
};
