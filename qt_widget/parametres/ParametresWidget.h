#ifndef PARAMETRESWIDGET_H
#define PARAMETRESWIDGET_H

#include <QList>
#include <QWidget>

class ApercuTheme;
class QCheckBox;
class QLabel;
class QPushButton;
class QStackedWidget;

// Écran Paramètres, en trois onglets :
// Personnalisation (thèmes et animations), Données (sauvegarde, restauration,
// exemple, réinitialisation) et À propos.
// Les actions sur la base sont demandées par signaux : c'est la fenêtre principale qui possède les gestionnaires.
class ParametresWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ParametresWidget(QWidget *parent = nullptr);

    void afficherOnglet(int index);

signals:
    void themeChoisi(const QString &id);
    void demanderSauvegarde();
    void demanderRestauration();
    void demanderExemple();
    void demanderReinitialisation();

public slots:
    void rafraichir();

private:
    QWidget *construirePersonnalisation();
    QWidget *construireDonnees();
    QWidget *construireAPropos();

    QStackedWidget *m_onglets;
    QList<QPushButton *> m_boutonsOnglets;
    QList<ApercuTheme *> m_apercus;
    QCheckBox *m_animations;
    QPushButton *m_boutonExemple;
    QLabel *m_emplacement;
};

#endif // PARAMETRESWIDGET_H
