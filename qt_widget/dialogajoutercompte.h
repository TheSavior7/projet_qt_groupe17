#ifndef DIALOGAJOUTERCOMPTE_H
#define DIALOGAJOUTERCOMPTE_H

#include <QDialog>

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
    QString typeCompte() const;
    double soldeInitial() const;

    void remplirFormulaire(QString nom,QString type,double solde);

private:
    Ui::Dialog *ui;
};

#endif // DIALOGAJOUTERCOMPTE_H
