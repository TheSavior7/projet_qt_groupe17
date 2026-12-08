#pragma once
#include "GestionCompte.h"
#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

// Écran des comptes : patrimoine total, liste ordonnée, ajout, modification,
// suppression et déplacement d'un compte.
class ComptesWidget : public QWidget {
    Q_OBJECT
public:
    explicit ComptesWidget(GestionCompte *comptes, QWidget *parent = nullptr);

signals:
    void donneesModifiees();                // un compte a changé, les autres écrans se rafraîchissent
    void message(const QString &texte);

public slots:
    void rafraichir();

private slots:
    void nouveau();
    void modifier();
    void monter();
    void descendre();
    void supprimer();
    void surSelection();

private:
    int idSelectionne() const;
    void selectionner(int id);
    void deplacer(int sens);
    void majBoutons();

    GestionCompte *m_comptes;
    QTableWidget  *m_table;
    QLabel        *m_vide;
    QLabel        *m_patrimoine;
    QLabel        *m_nombre;
    QPushButton   *m_boutonModifier;
    QPushButton   *m_boutonMonter;
    QPushButton   *m_boutonDescendre;
    QPushButton   *m_boutonSupprimer;
};
