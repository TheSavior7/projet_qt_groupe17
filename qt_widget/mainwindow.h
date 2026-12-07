#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class GestionCompte;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

/*private slots:
    */
private slots:

    void on_btnComptes_clicked();

    void on_btnTableauBord_clicked();

    void on_btnTransactions_clicked();

    void on_btnBudgets_clicked();

    void on_btnCategories_clicked();

private:
    Ui::MainWindow *ui;
    GestionCompte *gestionCompte;

    void afficherComptes();
};
#endif // MAINWINDOW_H
