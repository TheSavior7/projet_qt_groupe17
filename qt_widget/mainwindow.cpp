#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dialogajoutercompte.h"
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->btnAjouterCompte,&QPushButton::clicked,this, [this](){
        DialogAjouterCompte formulaire(this);
        if(formulaire.exec() == QDialog::Accepted){
            QString nom = formulaire.nomCompte();
            QString type = formulaire.typeCompte();
            double solde = formulaire.soldeInitial();
            int ligne = ui->tableComptes->rowCount();
            ui->tableComptes->insertRow(ligne);
            ui->tableComptes->setItem(ligne,0,new QTableWidgetItem(nom));
            ui->tableComptes->setItem(ligne,1,new QTableWidgetItem(type));
            ui->tableComptes->setItem(ligne,2,new QTableWidgetItem(QString::number(solde,'f',2)));
            ui->tableComptes->setItem(ligne,3,new QTableWidgetItem(QString::number(solde,'f',2)));
            ui->tableComptes->setItem(ligne,4,new QTableWidgetItem("_"));

        }
    });

     connect(ui->btnModifierCompte,&QPushButton::clicked,this, [this](){
         int ligne = ui->tableComptes->currentRow();
         if (ligne == -1){
             QMessageBox::warning(this,"Attention","Veuillez sélectionner un compte.");
             return;
         }
         QString nom = ui->tableComptes->item(ligne,0)->text();
         QString type = ui->tableComptes->item(ligne,1)->text();
         double solde_initial = ui->tableComptes->item(ligne,2)->text().toDouble();
         DialogAjouterCompte formulaire(this);
         formulaire.remplirFormulaire(nom,type,solde_initial);
         if(formulaire.exec() == QDialog::Accepted){
             QString nouveauNom = formulaire.nomCompte();
             QString nouveauType = formulaire.typeCompte();
             double nouveauSolde_initial = formulaire.soldeInitial();
             ui->tableComptes->setItem(ligne,0,new QTableWidgetItem(nouveauNom));
             ui->tableComptes->setItem(ligne,1,new QTableWidgetItem(nouveauType));
             ui->tableComptes->setItem(ligne,2,new QTableWidgetItem(QString::number(nouveauSolde_initial,'f',2)));
             ui->tableComptes->setItem(ligne,3,new QTableWidgetItem(QString::number(nouveauSolde_initial,'f',2)));

         }
     });


}

MainWindow::~MainWindow()
{
    delete ui;
}



void MainWindow::on_btnComptes_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageComptes);
}


void MainWindow::on_btnTableauBord_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageTableauBord);
}


void MainWindow::on_btnTransactions_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageTransactions);

}


void MainWindow::on_btnBudgets_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageBudgets);

}


void MainWindow::on_btnCategories_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->pageCategories);

}

