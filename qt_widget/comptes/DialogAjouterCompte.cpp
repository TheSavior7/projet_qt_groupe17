#include "DialogAjouterCompte.h"
#include "Format.h"
#include "ui_DialogAjouterCompte.h"
#include <QMessageBox>

namespace {

// Un montant collé depuis un tableur ou un téléphone arrive souvent avec des
// espaces de milliers insécables et une virgule décimale.
double lireMontant(const QString &texte, bool *ok)
{
    QString propre = texte;
    propre.remove(QChar(0x00A0));
    propre.remove(QChar(0x202F));
    propre.remove(' ');
    propre.replace(',', '.');
    return propre.toDouble(ok);
}

} // namespace

DialogAjouterCompte::DialogAjouterCompte(QWidget *parent)
    : QDialog(parent) , ui(new Ui::DialogAjouterCompte)
{
    ui->setupUi(this);
    setWindowTitle("Compte");
    setMinimumWidth(420);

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
        bool ok = false;
        double solde_initial = lireMontant(ui->txtSoldeInitial->text(), &ok);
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

// L'index 0 est la ligne "Choisir un type", refusée avant l'appel
TypeCompte DialogAjouterCompte::typeChoisi() const
{
    const QList<TypeCompte> types = Format::typesCompte();
    const int index = ui->cmbTypeCompte->currentIndex() - 1;
    if (index < 0 || index >= types.size())
        return TypeCompte::Autre;
    return types.at(index);
}

double DialogAjouterCompte::soldeInitial() const
{
    bool ok = false;
    return lireMontant(ui->txtSoldeInitial->text(), &ok);
}

void DialogAjouterCompte::remplirFormulaire(const Compte &compte)
{
    ui->lblTitre->setText("Modifier le compte");
    ui->btnEnregistrerCompte->setText("Enregistrer les modifications");

    ui->txtnomCompte->setText(compte.getNom());
    ui->cmbTypeCompte->setCurrentIndex(Format::typesCompte().indexOf(compte.getType()) + 1);
    ui->txtSoldeInitial->setText(QString::number(compte.getSoldeInitial(), 'f', 0));
}
