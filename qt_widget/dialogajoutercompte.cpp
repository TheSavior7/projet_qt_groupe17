#include "dialogajoutercompte.h"
#include "ui_dialogAjouterCompte.h"
#include <QMessageBox>
#include<QRegularExpression>

DialogAjouterCompte::DialogAjouterCompte(QWidget *parent)
    : QDialog(parent) , ui(new Ui::Dialog)
{
    ui->setupUi(this);

    connect(ui->btnAnnulerCompte,&QPushButton::clicked,this, &QDialog::reject);

    connect(ui->btnEnregistrerCompte,&QPushButton::clicked,this,[this](){

        //controler le nom de compte saisi par l'utilisateur
        QString nom = ui->txtnomCompte->text().simplified();
        ui->txtnomCompte->setText(nom);
        if(nomCompte().isEmpty()){
            QMessageBox::warning(this,"Erreur","Le nom du compte est obligatoire.");
            return;
        }
        if(nom.size() > 30){
            QMessageBox::warning(this,"Erreur","Le nom du compte ne doit pas dépasser 30 caractères.");
            return ;
        }


        //verifier le type choisi
        if(ui->cmbTypeCompte->currentIndex() == 0){
            QMessageBox::warning(this,"Erreur","Veuillez choisir un type de compte.");
            return ;
        }


        //controler le solde initial
        bool ok;
        double solde_initial = ui->txtSoldeInitial->text().toDouble(&ok);
        if(!ok || solde_initial < 0){
            QMessageBox::warning(this,"Erreur","Veuillez entrer un montant numérique positif ou nul.");
            return ;
        }

        accept();
    });

}
DialogAjouterCompte::~DialogAjouterCompte()
{
    delete ui;
}

//RECUPERATION DES ENTREES DE L'UTILISATEUR DANS LE FORMULAIRE
QString DialogAjouterCompte::nomCompte() const{ return ui->txtnomCompte->text().simplified();}

QString DialogAjouterCompte::typeCompte() const{ return ui->cmbTypeCompte->currentText();}

double DialogAjouterCompte::soldeInitial() const{ return ui->txtSoldeInitial->text().toDouble();}

void DialogAjouterCompte::remplirFormulaire(QString nom, QString type, double solde_initial){
    ui->txtnomCompte->setText(nom);
    ui->cmbTypeCompte->setCurrentText(type);
    ui->txtSoldeInitial->setText(QString::number(solde_initial));
}
