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

// Fenêtre principale : une barre latérale à gauche, les sept écrans à droite.
// Elle possède les gestionnaires et les passe aux écrans.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void afficherPage(int index);
    void rafraichirTout();
    void basculerTheme();
    void reinitialiser();
    void afficherMessage(const QString &texte);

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

    QStackedWidget *pile;
    QButtonGroup *groupeNav;
    QList<QPushButton *> boutonsNav;
    QList<QString> iconesNav;
    QPushButton *boutonTheme;
    QPushButton *boutonReinitialiser;
    QLabel *bulle;
    QTimer *minuterieBulle;

    TableauBordWidget *pageTableau;
    ComptesWidget *pageComptes;
    TransactionsWidget *pageTransactions;
    BudgetsWidget *pageBudgets;
    CategoriesWidget *pageCategories;
    EcheancesWidget *pageEcheances;
    ObjectifsWidget *pageObjectifs;
};

#endif // MAINWINDOW_H
