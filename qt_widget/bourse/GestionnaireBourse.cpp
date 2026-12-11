#include "GestionnaireBourse.h"
#include "BaseDeDonnees.h"

#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTextStream>
#include <QVariant>

GestionnaireBourse::GestionnaireBourse()
{
}

namespace {

Titre lireTitre(const QSqlQuery &q)
{
    Titre t;
    t.id = q.value(0).toInt();
    t.symbole = q.value(1).toString();
    t.nom = q.value(2).toString();
    t.place = q.value(3).toString();
    t.devise = q.value(4).toString();
    return t;
}

Bougie lireBougie(const QSqlQuery &q)
{
    Bougie b;
    b.date = QDate::fromString(q.value(0).toString(), Qt::ISODate);
    b.ouverture = q.value(1).toDouble();
    b.haut = q.value(2).toDouble();
    b.bas = q.value(3).toDouble();
    b.cloture = q.value(4).toDouble();
    b.volume = q.value(5).toDouble();
    return b;
}

Position lirePosition(const QSqlQuery &q)
{
    Position p;
    p.setId(q.value(0).toInt());
    p.setTitreId(q.value(1).toInt());
    p.setQuantite(q.value(2).toDouble());
    p.setPrixAchat(q.value(3).toDouble());
    p.setFrais(q.value(4).toDouble());
    p.setDateAchat(QDate::fromString(q.value(5).toString(), Qt::ISODate));
    return p;
}

// Accepte la virgule décimale et les espaces de milliers
double nombre(QString texte, bool *ok)
{
    texte.remove(' ').remove(QChar(0x00A0)).replace(',', '.');
    return texte.toDouble(ok);
}

} // namespace

bool GestionnaireBourse::chargerCoursIntegres()
{
    QSqlQuery compte;
    if (compte.exec("SELECT COUNT(*) FROM titre") && compte.next() && compte.value(0).toInt() > 0)
        return true;

    QFile liste(":/marches/titres.csv");
    if (!liste.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_erreur = "La liste des titres fournis est introuvable.";
        return false;
    }
    QTextStream flux(&liste);
    flux.setCodec("UTF-8");
    flux.readLine();   // en-tête

    QSqlDatabase &db = BaseDeDonnees::instance().connexion();
    db.transaction();
    while (!flux.atEnd()) {
        const QStringList champs = flux.readLine().split(';');
        if (champs.size() < 4)
            continue;
        Titre t;
        t.symbole = champs[0];
        t.nom = champs[1];
        t.place = champs[2];
        t.devise = champs[3];
        const int id = creerTitre(t);
        QFile fichier(":/marches/" + t.symbole + ".csv");
        if (id <= 0 || !fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
            db.rollback();
            return false;
        }
        importerTexte(id, QString::fromUtf8(fichier.readAll()));
    }
    m_cacheTaux.clear();
    return db.commit();
}

int GestionnaireBourse::creerTitre(const Titre &titre)
{
    QSqlQuery q;
    q.prepare("INSERT INTO titre (symbole, nom, place, devise) VALUES (?, ?, ?, ?)");
    q.addBindValue(titre.symbole);
    q.addBindValue(titre.nom);
    q.addBindValue(titre.place);
    q.addBindValue(titre.devise);
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

int GestionnaireBourse::importerTexte(int titreId, const QString &texte)
{
    QStringList lignes = texte.split('\n');
    QSqlQuery q;
    q.prepare("INSERT OR REPLACE INTO cours (titre_id, date, ouverture, haut, bas, cloture, volume)"
              " VALUES (?, ?, ?, ?, ?, ?, ?)");
    int importes = 0;
    for (QString ligne : lignes) {
        ligne = ligne.trimmed();
        if (ligne.isEmpty())
            continue;
        const QStringList c = ligne.split(ligne.contains(';') ? ';' : ',');
        if (c.size() < 5)
            continue;
        QDate date = QDate::fromString(c[0].trimmed(), Qt::ISODate);
        if (!date.isValid())
            date = QDate::fromString(c[0].trimmed(), "dd/MM/yyyy");
        if (!date.isValid())
            continue;   // l'en-tête, ou une ligne illisible
        bool ok[5] = { true, true, true, true, true };
        const double o = nombre(c[1], &ok[0]);
        const double h = nombre(c[2], &ok[1]);
        const double b = nombre(c[3], &ok[2]);
        const double f = nombre(c[4], &ok[3]);
        const double v = c.size() > 5 ? nombre(c[5], &ok[4]) : 0;
        if (!ok[0] || !ok[1] || !ok[2] || !ok[3] || f <= 0 || h < b)
            continue;
        q.addBindValue(titreId);
        q.addBindValue(date.toString(Qt::ISODate));
        q.addBindValue(o);
        q.addBindValue(h);
        q.addBindValue(b);
        q.addBindValue(f);
        q.addBindValue(ok[4] ? v : 0.0);
        if (q.exec())
            importes++;
    }
    return importes;
}

int GestionnaireBourse::importerCours(const QString &chemin, const QString &symbole, const QString &nom,
                                      const QString &place, const QString &devise)
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_erreur = "Impossible de lire " + chemin;
        return -1;
    }
    int id = -1;
    if (auto existant = trouverSymbole(symbole)) {
        id = existant->id;
    } else {
        Titre t;
        t.symbole = symbole.trimmed().toUpper();
        t.nom = nom.trimmed().isEmpty() ? t.symbole : nom.trimmed();
        t.place = place.trimmed().isEmpty() ? "Importé" : place.trimmed();
        t.devise = devise;
        id = creerTitre(t);
        if (id <= 0)
            return -1;
    }
    QSqlDatabase &db = BaseDeDonnees::instance().connexion();
    db.transaction();
    const int n = importerTexte(id, QString::fromUtf8(fichier.readAll()));
    db.commit();
    m_cacheTaux.clear();
    if (n == 0)
        m_erreur = "Aucune ligne reconnue. Format attendu : date;ouverture;haut;bas;cloture;volume";
    return n;
}

QList<Titre> GestionnaireBourse::titres() const
{
    QList<Titre> liste;
    QSqlQuery q("SELECT id, symbole, nom, place, devise FROM titre ORDER BY id");
    while (q.next())
        liste << lireTitre(q);
    return liste;
}

std::optional<Titre> GestionnaireBourse::trouverTitre(int id) const
{
    QSqlQuery q;
    q.prepare("SELECT id, symbole, nom, place, devise FROM titre WHERE id = ?");
    q.addBindValue(id);
    if (q.exec() && q.next())
        return lireTitre(q);
    return std::nullopt;
}

std::optional<Titre> GestionnaireBourse::trouverSymbole(const QString &symbole) const
{
    QSqlQuery q;
    q.prepare("SELECT id, symbole, nom, place, devise FROM titre WHERE symbole = ?");
    q.addBindValue(symbole.trimmed().toUpper());
    if (q.exec() && q.next())
        return lireTitre(q);
    return std::nullopt;
}

QList<Bougie> GestionnaireBourse::cours(int titreId, const QDate &depuis) const
{
    QList<Bougie> liste;
    QSqlQuery q;
    q.prepare("SELECT date, ouverture, haut, bas, cloture, volume FROM cours"
              " WHERE titre_id = ? AND date >= ? ORDER BY date");
    q.addBindValue(titreId);
    q.addBindValue(depuis.isValid() ? depuis.toString(Qt::ISODate) : QString("0000"));
    if (q.exec()) {
        while (q.next())
            liste << lireBougie(q);
    }
    return liste;
}

std::optional<Bougie> GestionnaireBourse::coursAu(int titreId, const QDate &date) const
{
    QSqlQuery q;
    q.prepare("SELECT date, ouverture, haut, bas, cloture, volume FROM cours"
              " WHERE titre_id = ? AND date <= ? ORDER BY date DESC LIMIT 1");
    q.addBindValue(titreId);
    q.addBindValue(date.toString(Qt::ISODate));
    if (q.exec() && q.next())
        return lireBougie(q);
    return std::nullopt;
}

QDate GestionnaireBourse::dernierJourCote() const
{
    QSqlQuery q("SELECT MAX(date) FROM cours");
    if (q.next())
        return QDate::fromString(q.value(0).toString(), Qt::ISODate);
    return QDate();
}

double GestionnaireBourse::tauxEnFcfa(const QString &devise, const QDate &date) const
{
    if (devise == "XOF")
        return 1.0;
    if (devise == "EUR")
        return FCFA_PAR_EURO;

    const QString cle = devise + date.toString(Qt::ISODate);
    auto trouve = m_cacheTaux.constFind(cle);
    if (trouve != m_cacheTaux.constEnd())
        return trouve.value();

    // Le franc CFA suit l'euro : un dollar vaut 655,957 F CFA divisés par le cours de l'euro en dollars
    double taux = 0;
    if (devise == "USD") {
        if (auto eurusd = trouverSymbole("EURUSD")) {
            if (auto b = coursAu(eurusd->id, date))
                taux = FCFA_PAR_EURO / b->cloture;
        }
        if (taux <= 0)
            taux = FCFA_PAR_EURO / 1.10;   // sans cours connu : ordre de grandeur, jamais affiché seul
    }
    m_cacheTaux.insert(cle, taux);
    return taux;
}

QList<Position> GestionnaireBourse::positions() const
{
    QList<Position> liste;
    QSqlQuery q("SELECT id, titre_id, quantite, prix_achat, frais, date_achat FROM position ORDER BY id");
    while (q.next())
        liste << lirePosition(q);
    return liste;
}

bool GestionnaireBourse::ajouter(Position &position)
{
    if (position.getQuantite() <= 0 || position.getPrixAchat() <= 0 || !position.getDateAchat().isValid()) {
        m_erreur = "La quantité et le prix doivent être positifs, et la date valide.";
        return false;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO position (titre_id, quantite, prix_achat, frais, date_achat) VALUES (?, ?, ?, ?, ?)");
    q.addBindValue(position.getTitreId());
    q.addBindValue(position.getQuantite());
    q.addBindValue(position.getPrixAchat());
    q.addBindValue(position.getFrais());
    q.addBindValue(position.getDateAchat().toString(Qt::ISODate));
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        return false;
    }
    position.setId(q.lastInsertId().toInt());
    return true;
}

bool GestionnaireBourse::modifier(const Position &position)
{
    if (position.getQuantite() <= 0 || position.getPrixAchat() <= 0 || !position.getDateAchat().isValid()) {
        m_erreur = "La quantité et le prix doivent être positifs, et la date valide.";
        return false;
    }
    QSqlQuery q;
    q.prepare("UPDATE position SET titre_id = ?, quantite = ?, prix_achat = ?, frais = ?, date_achat = ? WHERE id = ?");
    q.addBindValue(position.getTitreId());
    q.addBindValue(position.getQuantite());
    q.addBindValue(position.getPrixAchat());
    q.addBindValue(position.getFrais());
    q.addBindValue(position.getDateAchat().toString(Qt::ISODate));
    q.addBindValue(position.getId());
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        return false;
    }
    return true;
}

bool GestionnaireBourse::supprimer(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM position WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        m_erreur = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

Valorisation GestionnaireBourse::valoriser(const Position &position, const QDate &date) const
{
    Valorisation v;
    const std::optional<Titre> titre = trouverTitre(position.getTitreId());
    if (!titre)
        return v;
    v.coutRevient = position.getQuantite() * position.getPrixAchat()
                        * tauxEnFcfa(titre->devise, position.getDateAchat())
                    + position.getFrais();
    if (auto b = coursAu(titre->id, date)) {
        v.dernierCours = b->cloture;
        v.dateCours = b->date;
        v.valeur = position.getQuantite() * b->cloture * tauxEnFcfa(titre->devise, b->date);
    }
    v.plusValue = v.valeur - v.coutRevient;
    v.pourcentage = v.coutRevient > 0 ? v.plusValue / v.coutRevient * 100.0 : 0;
    return v;
}

double GestionnaireBourse::valeurPortefeuille(const QDate &date) const
{
    double total = 0;
    for (const Position &p : positions()) {
        if (p.getDateAchat() <= date)   // une position n'existe qu'à partir de son achat
            total += valoriser(p, date).valeur;
    }
    return total;
}
