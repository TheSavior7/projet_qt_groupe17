#ifndef DIALOGOBJECTIF_H
#define DIALOGOBJECTIF_H
#include <QDialog>
#include "Objectif.h"

class GestionCompte;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

// Formulaire d'un objectif d'épargne. Il remplit un Objectif, l'écran l'enregistre.
class DialogObjectif : public QDialog
{
    Q_OBJECT
public:
    explicit DialogObjectif(GestionCompte *comptes, QWidget *parent = nullptr);

    void remplir(const Objectif &o);
    Objectif objectif() const;

private slots:
    void verifier();

private:
    GestionCompte *m_comptes;
    int m_id = -1;
    QLabel *m_titre;
    QLineEdit *m_nom;
    QDoubleSpinBox *m_cible;
    QDateEdit *m_echeance;
    QComboBox *m_compte;
    QLabel *m_erreur;
};

#endif // DIALOGOBJECTIF_H
