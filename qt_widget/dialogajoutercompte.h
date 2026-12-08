#ifndef DIALOGAJOUTERCOMPTE_H
#define DIALOGAJOUTERCOMPTE_H

#include <QDialog>
#include "compte.h"
#include "typecompte.h"

namespace Ui {
    class Dialog;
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
    Ui::Dialog *ui;
};

#endif // DIALOGAJOUTERCOMPTE_H
