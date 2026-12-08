#include "EchangeCsv.h"
#include "GestionCompte.h"
#include "GestionnaireCategories.h"
#include "GestionnaireTransaction.h"
#include <QFile>
#include <QHash>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTextStream>
#include <QVariant>

namespace {

const QStringList entetes = { "Date", "Description", "Catégorie", "Compte", "Type", "Montant" };

double lireMontant(QString texte, bool *ok)
{
    texte.remove(QChar(0x00A0));
    texte.remove(QChar(0x202F));
    texte.remove(' ');
    texte.remove("FCFA", Qt::CaseInsensitive);
    texte.remove("F", Qt::CaseInsensitive);
    texte.replace(',', '.');
    return texte.toDouble(ok);
}

QDate lireDate(const QString &texte)
{
    QDate date = QDate::fromString(texte.trimmed(), Qt::ISODate);
    if (!date.isValid())
        date = QDate::fromString(texte.trimmed(), "dd/MM/yyyy");
    return date;
}

// Sans accent ni majuscule : "Dépense", "depense" et "DEPENSE" se valent
QString cle(QString texte)
{
    texte = texte.trimmed().toLower();
    texte.replace(QChar(0xE9), 'e');
    texte.replace(QChar(0xE8), 'e');
    return texte;
}

} // namespace

EchangeCsv::EchangeCsv(GestionnaireTransaction *transactions, GestionCompte *comptes,
                       GestionnaireCategories *categories)
    : m_transactions(transactions), m_comptes(comptes), m_categories(categories)
{
}

QString EchangeCsv::proteger(const QString &champ)
{
    if (!champ.contains(';') && !champ.contains('"') && !champ.contains('\n'))
        return champ;
    QString copie = champ;
    copie.replace("\"", "\"\"");
    return "\"" + copie + "\"";
}

QStringList EchangeCsv::decouper(const QString &ligne)
{
    QStringList champs;
    QString courant;
    bool entreGuillemets = false;
    for (int i = 0; i < ligne.size(); i++) {
        const QChar c = ligne[i];
        if (entreGuillemets) {
            if (c == '"' && i + 1 < ligne.size() && ligne[i + 1] == '"') {
                courant += '"';
                i++;
            } else if (c == '"') {
                entreGuillemets = false;
            } else {
                courant += c;
            }
        } else if (c == '"') {
            entreGuillemets = true;
        } else if (c == ';') {
            champs << courant;
            courant.clear();
        } else {
            courant += c;
        }
    }
    champs << courant;
    return champs;
}

bool EchangeCsv::exporter(const QList<Transaction> &liste, const QString &chemin)
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        m_erreur = "Impossible d'écrire le fichier : " + fichier.errorString();
        return false;
    }

    QHash<int, QString> comptes;
    for (const Compte &c : m_comptes->consulterComptes())
        comptes.insert(c.getId(), c.getNom());
    QHash<int, QString> categories;
    for (const Categorie &c : m_categories->toutes())
        categories.insert(c.getId(), c.getNom());

    QTextStream sortie(&fichier);
    sortie.setCodec("UTF-8");
    sortie.setGenerateByteOrderMark(true);   // sans elle, Excel lit les accents de travers
    sortie << entetes.join(';') << "\n";
    for (const Transaction &t : liste) {
        QStringList champs;
        champs << t.getDate().toString(Qt::ISODate)
               << proteger(t.getDescription())
               << proteger(categories.value(t.getCategorieId()))
               << proteger(comptes.value(t.getCompteId()))
               << (t.getType() == TypeTransaction::Revenu ? "Revenu" : "Dépense")
               << QString::number(t.getMontant(), 'f', 0);
        sortie << champs.join(';') << "\n";
    }
    return true;
}

BilanImport EchangeCsv::importer(const QString &chemin)
{
    BilanImport bilan;
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        bilan.rejets << "Impossible d'ouvrir le fichier : " + fichier.errorString();
        return bilan;
    }
    QTextStream entree(&fichier);
    entree.setCodec("UTF-8");

    QHash<QString, int> comptes;
    for (const Compte &c : m_comptes->consulterComptes())
        comptes.insert(cle(c.getNom()), c.getId());
    // Une catégorie se reconnaît à son nom et à son type
    QHash<QString, Categorie> categories;
    for (const Categorie &c : m_categories->toutes())
        categories.insert(cle(c.getNom()), c);

    QSqlDatabase bd = QSqlDatabase::database();
    bd.transaction();

    int numero = 0;
    while (!entree.atEnd()) {
        const QString ligne = entree.readLine();
        numero++;
        if (ligne.trimmed().isEmpty())
            continue;
        const QStringList champs = decouper(ligne);
        if (numero == 1 && cle(champs.value(0)) == "date")
            continue;   // ligne d'en-tête
        if (champs.size() < 6) {
            bilan.rejets << QString("Ligne %1 : six colonnes attendues, %2 trouvées").arg(numero).arg(champs.size());
            continue;
        }

        const QDate date = lireDate(champs[0]);
        const QString description = champs[1].trimmed();
        const QString nomCategorie = champs[2].trimmed();
        const QString nomCompte = champs[3].trimmed();
        const QString type = cle(champs[4]);
        bool montantLisible = false;
        const double montant = lireMontant(champs[5], &montantLisible);

        if (!date.isValid()) {
            bilan.rejets << QString("Ligne %1 : date illisible (%2)").arg(numero).arg(champs[0]);
            continue;
        }
        if (!montantLisible || montant <= 0) {
            bilan.rejets << QString("Ligne %1 : montant illisible (%2)").arg(numero).arg(champs[5]);
            continue;
        }
        if (type != "revenu" && type != "depense") {
            bilan.rejets << QString("Ligne %1 : type inconnu (%2), Revenu ou Dépense attendu").arg(numero).arg(champs[4]);
            continue;
        }
        const TypeTransaction sens = type == "revenu" ? TypeTransaction::Revenu : TypeTransaction::Depense;
        if (!comptes.contains(cle(nomCompte))) {
            bilan.rejets << QString("Ligne %1 : compte inconnu (%2), créez-le d'abord").arg(numero).arg(nomCompte);
            continue;
        }

        // Catégorie absente : on la crée, plutôt que de perdre la ligne
        Categorie categorie = categories.value(cle(nomCategorie));
        if (categorie.getId() < 0) {
            categorie.setNom(nomCategorie.isEmpty() ? (sens == TypeTransaction::Revenu ? "Autres revenus"
                                                                                       : "Autres dépenses")
                                                    : nomCategorie);
            categorie.setType(sens);
            categorie.setCouleur("#7F8C8D");
            if (categories.contains(cle(categorie.getNom()))) {
                categorie = categories.value(cle(categorie.getNom()));
            } else if (m_categories->creer(categorie)) {
                categories.insert(cle(categorie.getNom()), categorie);
                bilan.categoriesCreees++;
            } else {
                bilan.rejets << QString("Ligne %1 : %2").arg(numero).arg(m_categories->derniereErreur());
                continue;
            }
        }
        if (categorie.estInterne()) {
            bilan.rejets << QString("Ligne %1 : les virements se refont depuis l'écran Comptes").arg(numero);
            continue;
        }
        if (categorie.getType() != sens) {
            bilan.rejets << QString("Ligne %1 : la catégorie %2 n'est pas du type %3")
                                .arg(numero).arg(categorie.getNom(), champs[4].trimmed());
            continue;
        }

        // Un fichier importé deux fois ne double pas les transactions
        QSqlQuery existe;
        existe.prepare("SELECT COUNT(*) FROM transaction_ WHERE date = ? AND montant = ? AND type = ?"
                       " AND compte_id = ? AND COALESCE(description, '') = ?");
        existe.addBindValue(date.toString(Qt::ISODate));
        existe.addBindValue(montant);
        existe.addBindValue(static_cast<int>(sens));
        existe.addBindValue(comptes.value(cle(nomCompte)));
        existe.addBindValue(description);
        if (existe.exec() && existe.next() && existe.value(0).toInt() > 0) {
            bilan.doublons++;
            continue;
        }

        Transaction t(comptes.value(cle(nomCompte)), categorie.getId(), montant, date, description, sens);
        if (!m_transactions->enregistrerTransaction(t)) {
            bilan.rejets << QString("Ligne %1 : %2").arg(numero).arg(m_transactions->derniereErreur());
            continue;
        }
        bilan.importees++;
    }

    bd.commit();
    return bilan;
}
