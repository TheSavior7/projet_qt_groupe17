#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QIcon>
#include <QList>
#include <QString>

class QApplication;
class QLabel;
class QWidget;

// Les couleurs d'un thème. Chaque couleur a un seul rôle :
// encre pour le texte, gris pour le texte secondaire, bleu pour la sélection
// et le focus (l'accent du thème, pas toujours bleu), lime pour la carte du
// patrimoine, vert pour l'argent qui entre, rouge pour un budget dépassé ou
// une action destructrice. surAccent et surLime sont les textes posés sur
// l'accent et sur la carte du patrimoine.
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
    QColor surAccent;
    QColor surLime;
};

// Un thème proposé dans Paramètres, Personnalisation
struct DefinitionTheme
{
    QString id;
    QString nom;
    QString phrase;
    bool sombre;
    Couleurs couleurs;
};

class Theme
{
public:
    static void charger(QApplication &app);
    static void basculer(QApplication &app);          // passe du thème clair au thème nuit
    static void choisir(QApplication &app, const QString &id);
    static bool estSombre();
    static const Couleurs &couleurs();
    static const QList<DefinitionTheme> &themes();
    static QString themeActuel();

    // Les animations (écran de chargement, fondus) peuvent être coupées dans les paramètres
    static bool animations();
    static void activerAnimations(bool actives);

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

    static int m_index;
};

#endif // THEME_H
