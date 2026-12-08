#pragma once
#include "GestionCompte.h"
#include <QWidget>

class GestionnaireCategories;
class GestionnaireTransaction;
class QCheckBox;
class QLabel;
class QPushButton;
class QTableWidget;

// Écran des comptes : patrimoine total, liste ordonnée, ajout, modification,
// suppression, déplacement, archivage d'un compte, et virement entre deux comptes.
class ComptesWidget : public QWidget {
    Q_OBJECT
public:
    ComptesWidget(GestionCompte *comptes, GestionnaireTransaction *transactions,
                  GestionnaireCategories *categories, QWidget *parent = nullptr);

signals:
    void donneesModifiees();                // un compte a changé, les autres écrans se rafraîchissent
    void message(const QString &texte);
    void ouvrirTransactions(int compteId);  // l'écran Transactions s'ouvre filtré sur ce compte

public slots:
    void rafraichir();

private slots:
    void nouveau();
    void modifier();
    void monter();
    void descendre();
    void supprimer();
    void basculerArchive();
    void virement();
    void voirTransactions();
    void surSelection();

private:
    int idSelectionne() const;
    void selectionner(int id);
    void deplacer(int sens);
    void majBoutons();

    GestionCompte *m_comptes;
    GestionnaireTransaction *m_transactions;
    GestionnaireCategories *m_categories;
    QCheckBox     *m_voirArchives;
    QPushButton   *m_boutonArchiver;
    QPushButton   *m_boutonVirement;
    QPushButton   *m_boutonTransactions;
    QTableWidget  *m_table;
    QLabel        *m_vide;
    QLabel        *m_patrimoine;
    QLabel        *m_nombre;
    QPushButton   *m_boutonModifier;
    QPushButton   *m_boutonMonter;
    QPushButton   *m_boutonDescendre;
    QPushButton   *m_boutonSupprimer;
};
