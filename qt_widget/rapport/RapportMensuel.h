#ifndef RAPPORTMENSUEL_H
#define RAPPORTMENSUEL_H
#include <QDate>
#include <QImage>
#include <QSizeF>
#include <QString>

class GestionCompte;
class GestionnaireBudgets;
class GestionnaireCategories;
class GestionnaireEcheances;
class GestionnaireTransaction;
class QPainter;
class QTextDocument;

// Rapport d'un mois, enregistré en PDF : l'essentiel en quatre chiffres, l'évolution du patrimoine,
// les dépenses par catégorie, les plus grosses dépenses, les budgets, les comptes, les échéances.
// Le sommaire renvoie à chaque partie, et la dernière page explique chaque chiffre.
class RapportMensuel
{
public:
    RapportMensuel(GestionCompte *comptes, GestionnaireTransaction *transactions,
                   GestionnaireCategories *categories, GestionnaireBudgets *budgets,
                   GestionnaireEcheances *echeances);

    // Le document se construit d'abord, puis s'écrit : on peut ainsi le vérifier sans fichier
    void construire(QTextDocument &document, const QDate &mois) const;
    bool exporterPdf(const QDate &mois, const QString &chemin);

    // Une page du document, pied de page compris, en points : sert au PDF comme à un aperçu en image
    static QSizeF taillePage();
    void dessinerPage(QPainter &peintre, QTextDocument &document, int index, const QDate &mois) const;

    QString derniereErreur() const { return m_erreur; }

private:
    static constexpr double marge = 16;        // millimètres
    static constexpr double margeBas = 12;
    static constexpr double hauteurPied = 22;  // points

    QString entete(const QDate &mois) const;
    QString sommaire() const;
    QString essentiel(const QDate &mois) const;
    QString patrimoine(const QDate &mois) const;
    QString categories(const QDate &mois) const;
    QString grossesDepenses(const QDate &mois) const;
    QString budgets(const QDate &mois) const;
    QString comptes(const QDate &mois) const;
    QString aVenir(const QDate &mois) const;
    QString lexique() const;
    QImage courbePatrimoine(const QDate &mois) const;

    double total(const QDate &mois, int type) const;   // hors virements

    GestionCompte *m_comptes;
    GestionnaireTransaction *m_transactions;
    GestionnaireCategories *m_categories;
    GestionnaireBudgets *m_budgets;
    GestionnaireEcheances *m_echeances;
    QString m_erreur;
};

#endif // RAPPORTMENSUEL_H
