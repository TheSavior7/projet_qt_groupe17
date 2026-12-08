#ifndef DIALOGECHEANCE_H
#define DIALOGECHEANCE_H
#include <QDialog>
#include "Echeance.h"

class GestionCompte;
class GestionnaireCategories;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;

// Formulaire d'une échéance, en création ou en modification.
// Il ne fait que remplir une Echeance : l'enregistrement revient à l'écran qui l'ouvre.
class DialogEcheance : public QDialog
{
    Q_OBJECT
public:
    DialogEcheance(GestionCompte *comptes, GestionnaireCategories *categories, QWidget *parent = nullptr);

    void remplir(const Echeance &e, bool modification);
    Echeance echeance() const;

private slots:
    void remplirCategories();
    void verifier();

private:
    TypeTransaction typeChoisi() const;

    GestionCompte *m_comptes;
    GestionnaireCategories *m_categories;
    int m_id = -1;

    QLabel *m_titre;
    QPushButton *m_boutonDepense;
    QPushButton *m_boutonRevenu;
    QDoubleSpinBox *m_montant;
    QLineEdit *m_description;
    QComboBox *m_compte;
    QComboBox *m_categorie;
    QComboBox *m_frequence;
    QDateEdit *m_date;
    QCheckBox *m_active;
    QLabel *m_erreur;
    QPushButton *m_boutonEnregistrer;
};

#endif // DIALOGECHEANCE_H
