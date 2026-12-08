#ifndef DIALOGAJOUTERCOMPTE_H
#define DIALOGAJOUTERCOMPTE_H

#include <QDialog>
#include "Compte.h"
#include "TypeCompte.h"

namespace Ui {
    class DialogAjouterCompte;
}

class DialogAjouterCompte : public QDialog
{
    Q_OBJECT
public:
    explicit DialogAjouterCompte(QWidget *parent = nullptr);
    ~DialogAjouterCompte();

    QString nomCompte() const;
    TypeCompte typeChoisi() const;
    double soldeInitial() const;

    void remplirFormulaire(const Compte &compte);

private:
    Ui::DialogAjouterCompte *ui;
};

#endif // DIALOGAJOUTERCOMPTE_H
