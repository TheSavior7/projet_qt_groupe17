#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QIcon>
#include <QString>

class QApplication;
class QLabel;
class QWidget;

// Les couleurs de l'application. Chaque couleur a un seul rôle :
// encre pour le texte, gris pour le texte secondaire, bleu pour la sélection
// et le focus, lime pour la carte du patrimoine, vert pour l'argent qui entre,
// rouge pour un budget dépassé ou une action destructrice.
struct Couleurs
{
    QColor fond;
    QColor surface;
    QColor survol;
    QColor bordure;
    QColor encre;
    QColor gris;
    QColor bleu;
    QColor lime;
    QColor vert;
    QColor orange;
    QColor rouge;
};

class Theme
{
public:
    static void charger(QApplication &app);
    static void basculer(QApplication &app);
    static bool estSombre();
    static const Couleurs &couleurs();

    // Icône SVG des ressources, peinte dans la couleur demandée
    static QIcon icone(const QString &nom, const QColor &couleur);

    // Petit rond plein, pour montrer la couleur d'une catégorie dans une liste
    static QIcon pastille(const QColor &couleur);

    // Petits constructeurs pour garder les mêmes styles sur toutes les pages
    static QLabel *titre(const QString &texte, QWidget *parent = nullptr);
    static QLabel *texte(const QString &texte, const char *role, QWidget *parent = nullptr);
    static QLabel *etiquetteChamp(const QString &texte, QWidget *parent = nullptr);
    static void changerRole(QWidget *widget, const char *role);   // relit la feuille de style
    static QWidget *enTete(const QString &titre, const QString &phrase,
                           QWidget *action = nullptr, QWidget *parent = nullptr);

private:
    static void appliquer(QApplication &app);
    static QString feuilleDeStyle(const Couleurs &c);

    static bool m_sombre;
};

#endif // THEME_H
