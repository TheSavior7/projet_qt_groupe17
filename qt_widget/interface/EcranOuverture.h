#ifndef ECRANOUVERTURE_H
#define ECRANOUVERTURE_H

#include <QElapsedTimer>
#include <QWidget>

class QTimer;

// Écran d'ouverture posé sur la fenêtre principale.
// Le nom entre lettre par lettre dans une capsule qu'une barre remplit en trois paliers,
// et s'inverse là où la barre est passée ; puis la capsule se creuse et grandit
// jusqu'à découvrir l'application. Environ 2,6 secondes.
//
// Le dessin est une fonction de l'instant t (en secondes) : dessiner(p, t).
// Un instant figé, par l'argument --ouverture=1.2, sert à vérifier chaque étape sur une capture.
class EcranOuverture : public QWidget
{
    Q_OBJECT

public:
    static constexpr double DUREE = 2.6;

    explicit EcranOuverture(QWidget *parent, double instantFige = -1);

    void dessiner(QPainter &p, double t) const;

signals:
    void termine();

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *objet, QEvent *event) override;

private:
    double instant() const;

    double m_fige;
    QElapsedTimer m_horloge;
    QTimer *m_minuterie;
};

#endif // ECRANOUVERTURE_H
