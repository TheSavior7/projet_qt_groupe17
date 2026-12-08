#pragma once
#include <QDialog>
#include "TypeTransaction.h"

class Transaction;
class GestionnaireTransaction;
class GestionCompte;
class GestionnaireCategories;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;

// Formulaire d'une transaction, en création ou en modification.
class DialogTransaction : public QDialog {
    Q_OBJECT
public:
    DialogTransaction(GestionnaireTransaction *transactions, GestionCompte *comptes,
                      GestionnaireCategories *categories, QWidget *parent = nullptr);

    void modifier(const Transaction &transaction);
    void choisirCompte(int compteId);

private slots:
    void changerType();
    void enregistrer();
    void suggererCategorie();

private:
    TypeTransaction typeChoisi() const;
    void remplirCategories();
    void majDisponibilite();

    GestionnaireTransaction *m_transactions;
    GestionCompte           *m_comptes;
    GestionnaireCategories  *m_categories;

    QLabel         *m_titre;
    QPushButton    *m_boutonDepense;
    QPushButton    *m_boutonRevenu;
    QDoubleSpinBox *m_montant;
    QDateEdit      *m_date;
    QComboBox      *m_compte;
    QComboBox      *m_categorie;
    QLineEdit      *m_description;
    QLabel         *m_erreur;
    QPushButton    *m_boutonEnregistrer;
    int             m_id = -1;
    bool            m_categorieChoisie = false;   // le choix de l'utilisateur passe avant la suggestion
};
