#ifndef DIALOGVIREMENT_H
#define DIALOGVIREMENT_H
#include <QDialog>

class GestionCompte;
class GestionnaireCategories;
class GestionnaireTransaction;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

// Virement d'un compte à l'autre : retrait Mobile Money vers la caisse, dépôt sur le livret.
// L'argent change de place sans être gagné ni dépensé, il reste donc hors des statistiques.
class DialogVirement : public QDialog
{
    Q_OBJECT
public:
    DialogVirement(GestionnaireTransaction *transactions, GestionCompte *comptes,
                   GestionnaireCategories *categories, QWidget *parent = nullptr);

    void choisirSource(int compteId);

private slots:
    void enregistrer();

private:
    GestionnaireTransaction *m_transactions;
    GestionCompte *m_comptes;
    GestionnaireCategories *m_categories;
    QComboBox *m_source;
    QComboBox *m_destination;
    QDoubleSpinBox *m_montant;
    QDateEdit *m_date;
    QLineEdit *m_description;
    QLabel *m_erreur;
};

#endif // DIALOGVIREMENT_H
