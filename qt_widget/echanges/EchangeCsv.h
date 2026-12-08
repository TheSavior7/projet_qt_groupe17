#ifndef ECHANGECSV_H
#define ECHANGECSV_H
#include <QList>
#include <QString>
#include <QStringList>
#include "Transaction.h"

class GestionCompte;
class GestionnaireCategories;
class GestionnaireTransaction;

// Ce que l'import a fait, ligne par ligne
struct BilanImport
{
    int importees = 0;
    int doublons = 0;              // déjà présentes, laissées de côté
    int categoriesCreees = 0;
    QStringList rejets;            // "Ligne 4 : compte inconnu (Wave)"
};

// Export et import des transactions au format CSV, lisible par Excel et LibreOffice.
// Colonnes : Date;Description;Catégorie;Compte;Type;Montant
// Le point-virgule sépare les colonnes, comme l'attend un tableur réglé en français.
class EchangeCsv
{
public:
    EchangeCsv(GestionnaireTransaction *transactions, GestionCompte *comptes,
               GestionnaireCategories *categories);

    bool exporter(const QList<Transaction> &liste, const QString &chemin);
    BilanImport importer(const QString &chemin);

    QString derniereErreur() const { return m_erreur; }

    // Découpe une ligne en colonnes : un champ entre guillemets peut contenir un point-virgule
    static QStringList decouper(const QString &ligne);

private:
    static QString proteger(const QString &champ);

    GestionnaireTransaction *m_transactions;
    GestionCompte *m_comptes;
    GestionnaireCategories *m_categories;
    QString m_erreur;
};

#endif // ECHANGECSV_H
