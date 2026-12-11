#ifndef TRANSACTIONSWIDGET_H
#define TRANSACTIONSWIDGET_H

#include <QHash>
#include <QWidget>
#include <functional>
#include "Categorie.h"
#include "FiltreTransaction.h"
#include "GestionnaireCategories.h"
#include "GestionnaireTransaction.h"
#include "GestionCompte.h"
#include "HistoriqueTransactions.h"

class QButtonGroup;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTimer;

// Écran des transactions : liste filtrée, ajout, modification, suppression.
// Les filtres s'appliquent pendant la saisie, sans bouton à valider.
class TransactionsWidget : public QWidget
{
    Q_OBJECT

public:
    TransactionsWidget(GestionnaireTransaction *transactions, GestionCompte *comptes,
                       GestionnaireCategories *categories, QWidget *parent = nullptr);

signals:
    void donneesModifiees();
    void message(const QString &texte);
    void messageAnnulable(const QString &texte, std::function<void()> annuler);

public:
    void brancherHistorique(HistoriqueTransactions *historique) { m_historique = historique; }

public slots:
    void rafraichir();          // relit la liste avec les filtres en cours
    void rafraichirListes();    // recharge les comptes et les catégories des filtres
    void nouvelleTransaction();
    void filtrerSurCompte(int compteId);   // ouvre la liste sur les seules transactions de ce compte

private slots:
    void modifier();
    void supprimer();
    void surSelection();
    void effacerFiltres();
    void surPeriode();
    void exporterCsv();
    void importerCsv();

private:
    QWidget *construireFiltres();
    FiltreTransaction filtreCourant() const;
    int idSelectionne() const;

    GestionnaireTransaction *m_transactions;
    GestionCompte *m_comptes;
    GestionnaireCategories *m_categories;

    // Noms et couleurs gardés sous la main pour remplir le tableau sans requête par ligne
    QHash<int, Categorie> m_listeCategories;
    QHash<int, QString> m_nomsComptes;

    QLineEdit *m_recherche;
    QButtonGroup *m_groupeType;
    QComboBox *m_compte;
    QComboBox *m_categorie;
    QComboBox *m_periode;
    QWidget *m_dates;
    QDateEdit *m_debut;
    QDateEdit *m_fin;
    QDoubleSpinBox *m_min;
    QDoubleSpinBox *m_max;
    QPushButton *m_boutonEffacer;
    QTimer *m_attente;

    QPushButton *m_boutonNouveau;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSupprimer;
    QPushButton *m_boutonExporter;
    QPushButton *m_boutonImporter;
    QLabel *m_compteur;
    QTableWidget *m_table;
    QLabel *m_vide;
    QLabel *m_totalRevenus;
    QLabel *m_totalDepenses;
    QLabel *m_totalSolde;
    HistoriqueTransactions *m_historique = nullptr;
};

#endif // TRANSACTIONSWIDGET_H
