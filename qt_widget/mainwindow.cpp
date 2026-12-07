#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dialogajoutercompte.h"
#include <QMessageBox>
#include <QInputDialog>
#include "gestioncompte.h"
#include "compte.h"

TypeCompte convertirTypeCompte(QString type)
{
    if (type == "Mobile Money")
        return TypeCompte::MobileMoney;

    if (type == "Espèces")
        return TypeCompte::Especes;

    if (type == "Epargne")
        return TypeCompte::Epargne;

    if (type == "Banque")
        return TypeCompte::Banque;

    return TypeCompte::Autre;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    gestionCompte = new GestionCompte();

    connect(ui->btnAjouterCompte, &QPushButton::clicked, this, [this](){
        DialogAjouterCompte formulaire(this);
        if(formulaire.exec() == QDialog::Accepted){
            Compte nouveauCompte;
            nouveauCompte.setNom(formulaire.nomCompte());
            nouveauCompte.setType(convertirTypeCompte(formulaire.typeCompte()));
            nouveauCompte.setSoldeInitial(formulaire.soldeInitial());
            nouveauCompte.setPosition(gestionCompte->consulterComptes().size());
            if(gestionCompte->ajouterCompte(nouveauCompte)){
                afficherComptes();
                QMessageBox::information(this, "Succès", "Le compte a été ajouté.");
            }
            else{
                QMessageBox::warning(this, "Erreur","Impossible d'ajouter ce compte.");
            }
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
             Compte compteModifie;
             compteModifie.setNom(formulaire.nomCompte());
             compteModifie.setType(convertirTypeCompte(formulaire.typeCompte()));
             compteModifie.setSoldeInitial(formulaire.soldeInitial());
             compteModifie.setPosition(ligne);
             if (gestionCompte->modifierCompteParPosition(ligne, compteModifie)){
                 afficherComptes();
                 QMessageBox::information(this,"Succès", "Le compte a été modifié.");
             }
             else
             {
                 QMessageBox::warning(this,"Erreur", "Impossible de modifier ce compte.");
             }
         }
     });


     connect(ui->btnSuprimerCompte,&QPushButton::clicked,this, [this](){
         int ligne = ui->tableComptes->currentRow();
         if(ligne == -1){
             QMessageBox::warning(this,"Attention","Veuillez sélectionner un compte.");
             return;
         }
         QString nom = ui->tableComptes->item(ligne,0)->text();
         QMessageBox::StandardButton reponse = QMessageBox::question(this,"Confirmation","Voulez-vous vraiment supprimer le compte " + nom + "?", QMessageBox::Yes | QMessageBox::No);
         if(reponse == QMessageBox::Yes){
             if (gestionCompte->supprimerCompteParPosition(ligne)) {
                         afficherComptes();
                         QMessageBox::information(this, "Succès", "Le compte a été supprimé.");
             } else {
                         QMessageBox::warning(this, "Erreur","Impossible de supprimer ce compte.");
             }
         }
     });


     connect(ui->btnReorganiserComptes,&QPushButton::clicked,this, [this](){
         int ligne = ui->tableComptes->currentRow();
         if(ligne == -1){
             QMessageBox::warning(this,"Attention","Veuillez sélectionner un compte.");
             return;
         }
         QStringList choix;
         choix << "Déplacer vers le haut" << "Déplacer vers le bas";

         QInputDialog boite(this);
         boite.setWindowTitle("REORGANISEZ LES COMPTES");
         boite.setLabelText("Choisissez une action :");
         boite.setComboBoxItems(choix);
         boite.setComboBoxEditable(false);
         boite.setOkButtonText("Valider");
         boite.setCancelButtonText("Annuler");
         boite.resize(350,160);

         if(boite.exec()!= QDialog::Accepted) return ;
         QString action =boite.textValue();

         int nouvelleLigne = ligne;
         if (action == "Déplacer vers le haut" && ligne > 0)
             nouvelleLigne = ligne - 1;
         else if (action == "Déplacer vers le bas" && ligne < ui->tableComptes->rowCount() - 1)
             nouvelleLigne = ligne + 1;
            if (nouvelleLigne != ligne) {
                if (gestionCompte->echangerPositions(ligne, nouvelleLigne)) {
                    afficherComptes();
                    ui->tableComptes->selectRow(nouvelleLigne);
                }
                else {
                    QMessageBox::warning(this, "Erreur","Impossible de réorganiser les comptes.");
                }
            }
         });
}


void MainWindow::afficherComptes()
{
    // Récupérer les comptes du gestionnaire
    QList<Compte> comptes = gestionCompte->consulterComptes();

    // Vider le tableau
    ui->tableComptes->setRowCount(0);

    // Parcourir tous les comptes
    for (int i = 0; i < comptes.size(); i++)
    {
        int ligne = ui->tableComptes->rowCount();

        ui->tableComptes->insertRow(ligne);

        QString nom = comptes[i].getNom();
        QString type;

        switch (comptes[i].getType())
        {
            case TypeCompte::MobileMoney:
                type = "Mobile Money";
                break;

            case TypeCompte::Especes:
                type = "Espèces";
                break;

            case TypeCompte::Epargne:
                type = "Epargne";
                break;

            case TypeCompte::Banque:
                type = "Banque";
                break;

            case TypeCompte::Autre:
                type = "Autre";
                break;
        }

        double solde = comptes[i].getSoldeInitial();

        ui->tableComptes->setItem(ligne, 0, new QTableWidgetItem(nom));
        ui->tableComptes->setItem(ligne, 1, new QTableWidgetItem(type));
        ui->tableComptes->setItem(ligne, 2, new QTableWidgetItem(QString::number(solde, 'f', 2)));
        ui->tableComptes->setItem(ligne, 3, new QTableWidgetItem(QString::number(solde, 'f', 2)));
        ui->tableComptes->setItem(ligne, 4, new QTableWidgetItem("_"));
    }
}


MainWindow::~MainWindow()
{
    delete gestionCompte;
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

