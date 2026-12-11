#ifndef DIALOGPOSITION_H
#define DIALOGPOSITION_H

#include "Position.h"
#include <QDialog>

class GestionnaireBourse;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;

// Saisie d'une position : quel titre, combien, à quel prix et quand.
// Le prix proposé est le cours de clôture du jour d'achat choisi.
class DialogPosition : public QDialog
{
    Q_OBJECT

public:
    DialogPosition(GestionnaireBourse *bourse, int titreId = -1, QWidget *parent = nullptr);

    void remplir(const Position &position);
    Position position() const;

private slots:
    void proposerPrix();
    void majResume();
    void verifier();

private:
    GestionnaireBourse *m_bourse;
    int m_id = 0;
    bool m_prixTouche = false;

    QLabel *m_titre;
    QComboBox *m_valeur;
    QDoubleSpinBox *m_quantite;
    QDoubleSpinBox *m_prix;
    QDateEdit *m_date;
    QDoubleSpinBox *m_frais;
    QLabel *m_resume;
    QLabel *m_erreur;
};

#endif // DIALOGPOSITION_H
