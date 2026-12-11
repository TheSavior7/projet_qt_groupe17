#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>
#include "GestionCompte.h"
#include "GestionnaireTransaction.h"
#include "GestionnaireCategories.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireEcheances.h"
#include "GestionnaireObjectifs.h"
#include "GestionnaireBourse.h"
#include "HistoriqueTransactions.h"
#include <functional>

class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTimer;
class TableauBordWidget;
class ComptesWidget;
class TransactionsWidget;
class BudgetsWidget;
class CategoriesWidget;
class EcheancesWidget;
class ObjectifsWidget;
class BourseWidget;
class ParametresWidget;

// Fenêtre principale : une barre latérale à gauche, les écrans à droite
// (huit écrans de travail, puis les paramètres en bas de la barre).
// Elle possède les gestionnaires et les passe aux écrans.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // instantOuverture : -1 pour jouer l'ouverture, une valeur en secondes pour la figer (captures)
    explicit MainWindow(QWidget *parent = nullptr, double instantOuverture = -1);

    // Message en bas de la fenêtre, avec un bouton Annuler quand annuler est fourni
    void afficherMessage(const QString &texte, std::function<void()> annuler = nullptr);

public slots:
    void afficherPage(int index);

private slots:
    void rafraichirTout();
    void appliquerTheme(const QString &id);
    void reinitialiser();
    void sauvegarder();
    void restaurer();
    void chargerExemple();
    void annuler();
    void retablir();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *construireBarreLaterale();
    QPushButton *ajouterBoutonNav(const QString &texte, const QString &icone, int index);
    void majIcones();
    void placerBulle();

    // L'ordre compte : les catégories et les budgets lisent les transactions
    GestionCompte gestionCompte;
    GestionnaireTransaction gestionTransactions;
    GestionnaireCategories gestionCategories;
    GestionnaireBudgets gestionBudgets;
    GestionnaireEcheances gestionEcheances;
    GestionnaireObjectifs gestionObjectifs;
    GestionnaireBourse gestionBourse;
    HistoriqueTransactions historique;

    QStackedWidget *pile;
    QButtonGroup *groupeNav;
    QList<QPushButton *> boutonsNav;
    QList<QString> iconesNav;
    QWidget *bulle;
    QLabel *texteBulle;
    QPushButton *boutonAnnuler;
    std::function<void()> actionAnnuler;
    QTimer *minuterieBulle;

    TableauBordWidget *pageTableau;
    ComptesWidget *pageComptes;
    TransactionsWidget *pageTransactions;
    BudgetsWidget *pageBudgets;
    CategoriesWidget *pageCategories;
    EcheancesWidget *pageEcheances;
    ObjectifsWidget *pageObjectifs;
    BourseWidget *pageBourse;
    ParametresWidget *pageParametres;
};

#endif // MAINWINDOW_H
