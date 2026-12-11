#include "RapportMensuel.h"
#include "Format.h"
#include "GestionCompte.h"
#include "GestionnaireBudgets.h"
#include "GestionnaireCategories.h"
#include "GestionnaireEcheances.h"
#include "GestionnaireTransaction.h"
#include "LiensPdf.h"
#include <QDateTime>
#include <QHash>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QAbstractTextDocumentLayout>
#include <QTextBlock>
#include <QMap>
#include <QTextDocument>
#include <QUrl>
#include <QtMath>
#include <algorithm>

namespace {

// Le papier est toujours clair : les couleurs du thème clair, sans dépendre de l'écran
const QString encre = "#101014";
const QString gris = "#6B6B76";
const QString grisPale = "#F2F4FB";
const QString bordure = "#E1E4EE";
const QString lime = "#C7EE30";
const QString vert = "#13804B";
const QString orange = "#B85E00";
const QString rouge = "#D92D20";

QString echapper(const QString &texte)
{
    return texte.toHtmlEscaped();
}

QString pourcent(double valeur, int decimales = 0)
{
    return QLocale(QLocale::French).toString(valeur, 'f', decimales) + " %";
}

QString moisCapitalise(const QDate &mois)
{
    QString texte = Format::mois(mois);
    texte[0] = texte[0].toUpper();
    return texte;
}

// Titre de partie : une ancre pour le sommaire, et un lien pour y revenir
QString titrePartie(const QString &ancre, int numero, const QString &titre, const QString &phrase)
{
    return QString("<a name=\"%1\"></a>"
                   "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" style=\"margin-top:26px\"><tr>"
                   "<td><span style=\"font-family:'Outfit SemiBold'; font-size:17pt; color:%2\">%3. %4</span></td>"
                   "<td align=\"right\" valign=\"bottom\"><a href=\"#sommaire\" style=\"color:%5; font-size:8.5pt;"
                   " text-decoration:none\">Retour au sommaire</a></td></tr></table>"
                   "<p style=\"color:%5; font-size:9.5pt; margin-top:2px; margin-bottom:10px\">%6</p>")
        .arg(ancre, encre).arg(numero).arg(titre, gris, phrase);
}

// Barre de proportion : deux cellules, la première pleine
QString barre(double part, const QString &couleur)
{
    const int largeur = qBound(1, qRound(part * 100), 100);
    QString html = "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>";
    html += QString("<td width=\"%1%\" bgcolor=\"%2\" style=\"font-size:4pt\">&nbsp;</td>").arg(largeur).arg(couleur);
    if (largeur < 100)
        html += QString("<td width=\"%1%\" bgcolor=\"%2\" style=\"font-size:4pt\">&nbsp;</td>").arg(100 - largeur).arg(grisPale);
    return html + "</tr></table>";
}

QString enTeteTableau(const QStringList &colonnes, const QList<bool> &aDroite)
{
    QString html = "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"7\"><tr>";
    for (int i = 0; i < colonnes.size(); i++)
        html += QString("<td align=\"%1\" style=\"color:%2; font-family:'Outfit Medium'; font-size:8.5pt;"
                        " border-bottom:1px solid %3\">%4</td>")
                    .arg(aDroite.value(i) ? "right" : "left", gris, bordure, colonnes[i]);
    return html + "</tr>";
}

} // namespace

RapportMensuel::RapportMensuel(GestionCompte *comptes, GestionnaireTransaction *transactions,
                               GestionnaireCategories *categories, GestionnaireBudgets *budgets,
                               GestionnaireEcheances *echeances)
    : m_comptes(comptes), m_transactions(transactions), m_categories(categories), m_budgets(budgets),
      m_echeances(echeances)
{
}

double RapportMensuel::total(const QDate &mois, int type) const
{
    FiltreTransaction filtre;
    filtre.type = type;
    filtre.dateDebut = mois;
    filtre.dateFin = mois.addMonths(1).addDays(-1);
    filtre.sansVirements = true;
    return m_transactions->somme(filtre);
}

QString RapportMensuel::entete(const QDate &mois) const
{
    return QString("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"22\" bgcolor=\"%1\"><tr><td>"
                   "<span style=\"font-family:'Outfit SemiBold'; font-size:15pt; color:%2\">Cashflood</span><br/>"
                   "<span style=\"font-size:9pt; color:#B9BAC4\">Rapport mensuel de vos finances</span>"
                   "<p style=\"margin-top:26px; font-family:'Outfit SemiBold'; font-size:30pt; color:#FFFFFF\">%3</p>"
                   "<span style=\"font-size:9pt; color:#B9BAC4\">Établi le %4, à partir des transactions enregistrées "
                   "dans l'application.</span></td></tr></table>")
        .arg(encre, lime, moisCapitalise(mois), Format::date(QDate::currentDate()));
}

QString RapportMensuel::sommaire() const
{
    const QList<QPair<QString, QString>> parties = {
        { "essentiel", "L'essentiel du mois" },
        { "patrimoine", "Évolution du patrimoine" },
        { "categories", "Dépenses par catégorie" },
        { "depenses", "Les plus grosses dépenses" },
        { "budgets", "Budgets" },
        { "comptes", "Comptes" },
        { "avenir", "À venir le mois prochain" },
        { "lexique", "Comment lire ce rapport" },
    };
    QString html = "<p style=\"margin-top:22px; font-family:'Outfit SemiBold'; font-size:11pt; color:" + encre
                   + "\"><a name=\"sommaire\"></a>Sommaire</p><p style=\"color:" + gris + "; font-size:8.5pt; margin-top:0px\">"
                   "Chaque ligne renvoie à sa partie.</p>"
                   "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"5\">";
    for (int i = 0; i < parties.size(); i++) {
        html += QString("<tr><td width=\"28\" style=\"color:%1; font-family:'Outfit Medium'\">%2</td>"
                        "<td style=\"border-bottom:1px solid %3\"><a href=\"#%4\" style=\"color:%5;"
                        " text-decoration:none\">%6</a></td></tr>")
                    .arg(gris).arg(i + 1).arg(bordure, parties[i].first, encre, parties[i].second);
    }
    html += "</table>";
    html += QString("<p style=\"margin-top:28px; color:%1; font-size:8.5pt\">"
                    "<span style=\"font-family:'Outfit Medium'; color:%2\">Pour parcourir ce rapport.</span> "
                    "Cliquez sur une ligne du sommaire pour aller à sa partie. À droite de chaque titre, "
                    "le lien Retour au sommaire ramène ici. La dernière partie explique ce que veut dire "
                    "chaque chiffre et comment il est calculé.</p>").arg(gris, encre);
    return html;
}

QString RapportMensuel::essentiel(const QDate &mois) const
{
    const QDate fin = mois.addMonths(1).addDays(-1);
    const double revenus = total(mois, static_cast<int>(TypeTransaction::Revenu));
    const double depenses = total(mois, static_cast<int>(TypeTransaction::Depense));
    const double epargne = revenus - depenses;
    const double patrimoineFin = m_comptes->patrimoineAu(fin);

    QString taux = "Sans objet";
    QString phrase;
    if (revenus > 0) {
        taux = pourcent(epargne / revenus * 100);
        if (epargne >= 0)
            phrase = QString("Vous avez gagné %1 et dépensé %2 : vous avez mis de côté %3, soit %4 de vos revenus.")
                         .arg(Format::montant(revenus), Format::montant(depenses), Format::montant(epargne), taux);
        else
            phrase = QString("Vous avez gagné %1 et dépensé %2 : il manque %3, pris sur l'argent déjà présent "
                             "sur vos comptes.")
                         .arg(Format::montant(revenus), Format::montant(depenses), Format::montant(-epargne));
    } else if (depenses > 0) {
        phrase = QString("Aucun revenu ce mois, pour %1 de dépenses, prises sur l'argent déjà présent sur vos comptes.")
                     .arg(Format::montant(depenses));
    } else {
        phrase = "Aucune transaction enregistrée ce mois.";
    }

    auto carte = [](const QString &fond, const QString &libelle, const QString &valeur, const QString &note,
                    const QString &couleurValeur) {
        return QString("<td width=\"50%\" bgcolor=\"%1\" style=\"padding:16px\">"
                       "<span style=\"font-family:'Outfit Medium'; font-size:8.5pt; color:%2\">%3</span><br/>"
                       "<span style=\"font-family:'Outfit SemiBold'; font-size:19pt; color:%4\">%5</span><br/>"
                       "<span style=\"font-size:8.5pt; color:%2\">%6</span></td>")
            .arg(fond, fond == lime ? encre : gris, libelle, couleurValeur, valeur, note);
    };

    QString html = titrePartie("essentiel", 1, "L'essentiel du mois", echapper(phrase));
    html += "<table width=\"100%\" cellspacing=\"8\" cellpadding=\"0\"><tr>";
    html += carte(lime, "Patrimoine à la fin du mois", Format::montant(patrimoineFin),
                  "Soldes des comptes et valeur des placements", encre);
    html += carte(grisPale, "Taux d'épargne", taux, "Part des revenus qui n'a pas été dépensée",
                  epargne < 0 ? rouge : encre);
    html += "</tr><tr>";
    html += carte(grisPale, "Revenus", Format::montantSigne(revenus, TypeTransaction::Revenu),
                  "Virements entre comptes exclus", vert);
    html += carte(grisPale, "Dépenses", Format::montantSigne(depenses, TypeTransaction::Depense),
                  "Virements entre comptes exclus", encre);
    return html + "</tr></table>";
}

QImage RapportMensuel::courbePatrimoine(const QDate &mois) const
{
    // Douze points : la valeur des comptes à la fin de chacun des douze derniers mois
    QList<double> valeurs;
    QStringList noms;
    const QLocale francais(QLocale::French);
    for (int i = 11; i >= 0; i--) {
        const QDate debut = mois.addMonths(-i);
        valeurs << m_comptes->patrimoineAu(debut.addMonths(1).addDays(-1));
        QString nom = francais.toString(debut, "MMM");
        nom[0] = nom[0].toUpper();
        noms << nom;
    }
    double minimum = *std::min_element(valeurs.begin(), valeurs.end());
    double maximum = *std::max_element(valeurs.begin(), valeurs.end());
    minimum = qMin(0.0, minimum);
    // Graduation ronde, prise dans la suite 1, 2, 5, 10, 20, 50... (en milliers)
    double pas = 1000;
    for (double facteur = 1; pas * 4 < maximum - minimum; facteur *= 10) {
        for (double unite : { 1000.0, 2000.0, 5000.0 }) {
            pas = unite * facteur;
            if (pas * 4 >= maximum - minimum)
                break;
        }
    }
    minimum = qFloor(minimum / pas) * pas;
    maximum = minimum + pas * 4;

    const int largeur = 2000;
    const int hauteur = 640;
    QImage image(largeur, hauteur, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF zone(170, 30, largeur - 230, hauteur - 110);
    QFont police("Outfit");
    police.setPixelSize(30);
    p.setFont(police);

    // Quatre lignes de repère avec leur montant
    for (int i = 0; i <= 4; i++) {
        const double valeur = minimum + (maximum - minimum) * i / 4.0;
        const double y = zone.bottom() - zone.height() * i / 4.0;
        p.setPen(QPen(QColor(bordure), 2, i == 0 ? Qt::SolidLine : Qt::DashLine));
        p.drawLine(QPointF(zone.left(), y), QPointF(zone.right(), y));
        p.setPen(QColor(gris));
        p.drawText(QRectF(0, y - 22, zone.left() - 18, 44), Qt::AlignRight | Qt::AlignVCenter,
                   Format::nombre(valeur));
    }

    QPainterPath ligne;
    QPainterPath aire;
    QList<QPointF> points;
    for (int i = 0; i < valeurs.size(); i++) {
        const double x = zone.left() + zone.width() * i / (valeurs.size() - 1);
        const double y = zone.bottom() - (valeurs[i] - minimum) / (maximum - minimum) * zone.height();
        points << QPointF(x, y);
        if (i == 0) {
            ligne.moveTo(x, y);
            aire.moveTo(x, zone.bottom());
        } else {
            ligne.lineTo(x, y);
        }
        aire.lineTo(x, y);
        p.setPen(QColor(gris));
        p.drawText(QRectF(x - 60, zone.bottom() + 18, 120, 40), Qt::AlignCenter, noms[i]);
    }
    aire.lineTo(zone.right(), zone.bottom());
    aire.closeSubpath();

    QColor remplissage(lime);
    remplissage.setAlpha(110);
    p.fillPath(aire, remplissage);
    p.setPen(QPen(QColor(encre), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(ligne);
    p.setBrush(QColor(encre));
    p.drawEllipse(points.last(), 11, 11);
    return image;
}

QString RapportMensuel::patrimoine(const QDate &mois) const
{
    const double debut = m_comptes->patrimoineAu(mois.addDays(-1));
    const double fin = m_comptes->patrimoineAu(mois.addMonths(1).addDays(-1));
    const double ecart = fin - debut;
    const double ilYAUnAn = m_comptes->patrimoineAu(mois.addMonths(-11).addDays(-1));

    QString html = titrePartie("patrimoine", 2, "Évolution du patrimoine",
                               "La valeur de vos comptes et de vos placements à la fin de chacun des douze derniers mois.");
    html += "<p><img src=\"cashflood://patrimoine.png\" width=\"670\"/></p>";
    html += enTeteTableau({ "Repère", "Montant" }, { false, true });
    auto ligne = [](const QString &libelle, const QString &valeur, const QString &couleur) {
        return QString("<tr><td style=\"border-bottom:1px solid %1\">%2</td>"
                       "<td align=\"right\" style=\"border-bottom:1px solid %1; color:%3; font-family:'Outfit Medium'\">%4</td></tr>")
            .arg(bordure, libelle, couleur, valeur);
    };
    html += ligne("Au début du mois", Format::montant(debut), encre);
    html += ligne("À la fin du mois", Format::montant(fin), encre);
    html += ligne("Variation sur le mois",
                  Format::montantSigne(ecart, ecart >= 0 ? TypeTransaction::Revenu : TypeTransaction::Depense),
                  ecart >= 0 ? vert : rouge);
    html += ligne("Variation sur douze mois",
                  Format::montantSigne(fin - ilYAUnAn, fin >= ilYAUnAn ? TypeTransaction::Revenu : TypeTransaction::Depense),
                  fin >= ilYAUnAn ? vert : rouge);
    return html + "</table>";
}

QString RapportMensuel::categories(const QDate &mois) const
{
    struct Part { QString nom; QString couleur; double montant; };
    QList<Part> parts;
    double somme = 0;
    for (const Categorie &c : m_categories->saisissables()) {
        if (c.getType() != TypeTransaction::Depense)
            continue;
        FiltreTransaction filtre;
        filtre.type = static_cast<int>(TypeTransaction::Depense);
        filtre.categorieId = c.getId();
        filtre.dateDebut = mois;
        filtre.dateFin = mois.addMonths(1).addDays(-1);
        const double montant = m_transactions->somme(filtre);
        if (montant > 0) {
            parts.append({ c.getNom(), c.getCouleur(), montant });
            somme += montant;
        }
    }
    std::sort(parts.begin(), parts.end(), [](const Part &a, const Part &b) { return a.montant > b.montant; });

    QString html = titrePartie("categories", 3, "Dépenses par catégorie",
                               "Où est parti l'argent, de la catégorie la plus lourde à la plus légère.");
    if (parts.isEmpty())
        return html + "<p style=\"color:" + gris + "\">Aucune dépense ce mois.</p>";

    html += enTeteTableau({ "", "Catégorie", "Part", "Montant", "%" }, { false, false, false, true, true });
    for (const Part &part : parts) {
        html += QString("<tr><td width=\"14\"><table cellspacing=\"0\" cellpadding=\"0\"><tr><td bgcolor=\"%1\""
                        " width=\"10\" style=\"font-size:6pt\">&nbsp;</td></tr></table></td>"
                        "<td width=\"30%\" style=\"border-bottom:1px solid %2\">%3</td>"
                        "<td width=\"34%\" style=\"border-bottom:1px solid %2\">%4</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %2; font-family:'Outfit Medium'\">%5</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %2; color:%6\">%7</td></tr>")
                    .arg(part.couleur, bordure, echapper(part.nom), barre(part.montant / somme, part.couleur),
                         Format::montant(part.montant), gris, pourcent(part.montant / somme * 100));
    }
    html += QString("<tr><td></td><td style=\"font-family:'Outfit SemiBold'\">Total</td><td></td>"
                    "<td align=\"right\" style=\"font-family:'Outfit SemiBold'\">%1</td><td></td></tr>")
                .arg(Format::montant(somme));
    return html + "</table>";
}

QString RapportMensuel::grossesDepenses(const QDate &mois) const
{
    FiltreTransaction filtre;
    filtre.type = static_cast<int>(TypeTransaction::Depense);
    filtre.dateDebut = mois;
    filtre.dateFin = mois.addMonths(1).addDays(-1);
    filtre.sansVirements = true;
    QList<Transaction> liste = m_transactions->rechercher(filtre);
    std::sort(liste.begin(), liste.end(),
              [](const Transaction &a, const Transaction &b) { return a.getMontant() > b.getMontant(); });

    QHash<int, QString> nomsCategories;
    for (const Categorie &c : m_categories->toutes())
        nomsCategories.insert(c.getId(), c.getNom());
    QHash<int, QString> nomsComptes;
    for (const Compte &c : m_comptes->consulterComptes())
        nomsComptes.insert(c.getId(), c.getNom());

    QString html = titrePartie("depenses", 4, "Les plus grosses dépenses",
                               "Les cinq sorties d'argent les plus importantes du mois.");
    if (liste.isEmpty())
        return html + "<p style=\"color:" + gris + "\">Aucune dépense ce mois.</p>";

    html += enTeteTableau({ "Date", "Description", "Catégorie", "Compte", "Montant" },
                          { false, false, false, false, true });
    for (int i = 0; i < liste.size() && i < 5; i++) {
        const Transaction &t = liste[i];
        html += QString("<tr><td style=\"border-bottom:1px solid %1; color:%2\">%3</td>"
                        "<td style=\"border-bottom:1px solid %1\">%4</td>"
                        "<td style=\"border-bottom:1px solid %1\">%5</td>"
                        "<td style=\"border-bottom:1px solid %1; color:%2\">%6</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %1; font-family:'Outfit Medium'\">%7</td></tr>")
                    .arg(bordure, gris, Format::date(t.getDate()),
                         echapper(t.getDescription().isEmpty() ? "Sans description" : t.getDescription()),
                         echapper(nomsCategories.value(t.getCategorieId())),
                         echapper(nomsComptes.value(t.getCompteId())),
                         Format::montantSigne(t.getMontant(), t.getType()));
    }
    return html + "</table>";
}

QString RapportMensuel::budgets(const QDate &mois) const
{
    QString html = titrePartie("budgets", 5, "Budgets",
                               "Chaque plafond comparé aux dépenses du mois dans ses catégories.");
    const QList<Budget> liste = m_budgets->tous();
    if (liste.isEmpty())
        return html + "<p style=\"color:" + gris + "\">Aucun budget défini. Un budget se crée dans l'écran Budgets.</p>";

    html += enTeteTableau({ "Budget", "Consommation", "Dépensé", "Plafond", "État" },
                          { false, false, true, true, false });
    for (const Budget &b : liste) {
        const double consomme = m_budgets->consommation(b, mois.month(), mois.year());
        const double taux = m_budgets->pourcentage(b, mois.month(), mois.year());
        QString etat = "Tenu";
        QString couleur = vert;
        if (taux > 100) {
            etat = "Dépassé";
            couleur = rouge;
        } else if (taux >= 80) {
            etat = "Proche";
            couleur = orange;
        }
        html += QString("<tr><td width=\"24%\" style=\"border-bottom:1px solid %1\">%2</td>"
                        "<td width=\"30%\" style=\"border-bottom:1px solid %1\">%3</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %1; font-family:'Outfit Medium'\">%4</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %1; color:%5\">%6</td>"
                        "<td style=\"border-bottom:1px solid %1; color:%7; font-family:'Outfit Medium'\">%8, %9</td></tr>")
                    .arg(bordure, echapper(b.getNom()), barre(qMin(1.0, taux / 100.0), couleur),
                         Format::montant(consomme), gris, Format::montant(b.getPlafond()), couleur, etat,
                         pourcent(taux));
    }
    return html + "</table>";
}

QString RapportMensuel::comptes(const QDate &mois) const
{
    const QDate fin = mois.addMonths(1).addDays(-1);
    QString html = titrePartie("comptes", 6, "Comptes", "Le solde de chaque compte à la fin du mois.");
    html += enTeteTableau({ "Compte", "Type", "Solde" }, { false, false, true });
    double somme = 0;
    for (const Compte &c : m_comptes->consulterComptes()) {
        const double solde = m_comptes->soldeAu(c.getId(), fin);
        somme += solde;
        QString nom = echapper(c.getNom());
        if (c.estArchive())
            nom += QString(" <span style=\"color:%1; font-size:8pt\">(archivé)</span>").arg(gris);
        html += QString("<tr><td style=\"border-bottom:1px solid %1\">%2</td>"
                        "<td style=\"border-bottom:1px solid %1; color:%3\">%4</td>"
                        "<td align=\"right\" style=\"border-bottom:1px solid %1; font-family:'Outfit Medium'; color:%5\">%6</td></tr>")
                    .arg(bordure, nom, gris, Format::typeCompte(c.getType()), solde < 0 ? rouge : encre,
                         Format::montant(solde));
    }
    html += QString("<tr><td style=\"font-family:'Outfit SemiBold'\">Patrimoine</td><td></td>"
                    "<td align=\"right\" style=\"font-family:'Outfit SemiBold'\">%1</td></tr>")
                .arg(Format::montant(somme));
    return html + "</table>";
}

QString RapportMensuel::aVenir(const QDate &mois) const
{
    const QDate debut = mois.addMonths(1);
    const QDate fin = debut.addMonths(1).addDays(-1);
    QString html = titrePartie("avenir", 7, "À venir le mois prochain",
                               "Les échéances qui créeront une transaction en " + Format::mois(debut) + ".");

    QHash<int, QString> nomsComptes;
    for (const Compte &c : m_comptes->consulterComptes())
        nomsComptes.insert(c.getId(), c.getNom());

    QString lignes;
    double entrees = 0;
    double sorties = 0;
    for (const Echeance &e : m_echeances->toutes()) {
        if (!e.estActive())
            continue;
        // Une échéance hebdomadaire tombe plusieurs fois dans le mois
        for (QDate date = e.getProchaineDate(); date <= fin; date = e.dateSuivante(date)) {
            if (date < debut)
                continue;
            lignes += QString("<tr><td style=\"border-bottom:1px solid %1; color:%2\">%3</td>"
                              "<td style=\"border-bottom:1px solid %1\">%4</td>"
                              "<td style=\"border-bottom:1px solid %1; color:%2\">%5</td>"
                              "<td align=\"right\" style=\"border-bottom:1px solid %1; font-family:'Outfit Medium'; color:%6\">%7</td></tr>")
                          .arg(bordure, gris, Format::date(date), echapper(e.getDescription()),
                               echapper(nomsComptes.value(e.getCompteId())),
                               e.getType() == TypeTransaction::Revenu ? vert : encre,
                               Format::montantSigne(e.getMontant(), e.getType()));
            if (e.getType() == TypeTransaction::Revenu)
                entrees += e.getMontant();
            else
                sorties += e.getMontant();
        }
    }
    if (lignes.isEmpty())
        return html + "<p style=\"color:" + gris + "\">Aucune échéance prévue. Les échéances se créent dans "
                      "l'écran Échéances.</p>";
    html += enTeteTableau({ "Date", "Description", "Compte", "Montant" }, { false, false, false, true });
    html += lignes + "</table>";
    html += QString("<p style=\"color:%1; font-size:9pt\">Au total, %2 prévus en entrée et %3 en sortie.</p>")
                .arg(gris, Format::montant(entrees), Format::montant(sorties));
    return html;
}

QString RapportMensuel::lexique() const
{
    const QList<QPair<QString, QString>> definitions = {
        { "Patrimoine", "La somme des soldes de tous vos comptes, archivés compris, plus la valeur des titres "
                        "en bourse au dernier cours connu. Le solde d'un compte est son solde de départ, "
                        "plus les revenus, moins les dépenses enregistrées." },
        { "Revenus et dépenses", "L'argent entré et sorti pendant le mois. Un virement d'un compte à l'autre "
                                 "n'en fait pas partie : l'argent change de place sans être gagné ni dépensé." },
        { "Taux d'épargne", "Revenus moins dépenses, divisé par les revenus. C'est la part de ce que vous avez "
                            "gagné qui n'est pas repartie. Sans revenu dans le mois, il n'a pas de sens et "
                            "n'est pas calculé." },
        { "Budget", "Un plafond de dépenses pour un mois, sur une ou plusieurs catégories. Il est dit proche à "
                    "partir de 80 % et dépassé au-delà de 100 %." },
        { "Échéance", "Une transaction qui revient, comme un loyer ou un salaire. L'application la crée "
                      "toute seule à sa date, puis prépare la suivante." },
    };
    QString html = titrePartie("lexique", 8, "Comment lire ce rapport",
                               "Ce que veut dire chaque chiffre, et comment il est calculé.");
    html += "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"8\">";
    for (const auto &d : definitions)
        html += QString("<tr><td width=\"26%\" valign=\"top\" style=\"font-family:'Outfit Medium'; border-bottom:1px solid %1\">%2</td>"
                        "<td style=\"border-bottom:1px solid %1; color:%3\">%4</td></tr>")
                    .arg(bordure, d.first, gris, echapper(d.second));
    html += "</table>";
    html += QString("<p style=\"margin-top:24px; color:%1; font-size:8.5pt\">Aucun chiffre de ce rapport n'est saisi "
                    "à la main : tous sont recalculés depuis les transactions enregistrées dans l'application.</p>"
                    "<p style=\"margin-top:14px\"><span style=\"font-family:'Outfit SemiBold'; font-size:12pt; color:%2\">Cashflood</span>"
                    "<br/><span style=\"color:%1; font-size:8.5pt\">Budget personnel</span></p>")
                .arg(gris, encre);
    return html;
}

void RapportMensuel::construire(QTextDocument &document, const QDate &mois) const
{
    // Mise en page à 72 points par pouce : un point vaut un pixel, quelle que soit la machine.
    // Sans cela, la taille des textes dépendrait du réglage d'affichage de Windows.
    static QImage reference = []() {
        QImage image(1, 1, QImage::Format_ARGB32);
        image.setDotsPerMeterX(qRound(72 / 0.0254));
        image.setDotsPerMeterY(qRound(72 / 0.0254));
        return image;
    }();
    document.documentLayout()->setPaintDevice(&reference);

    QFont police("Outfit");
    police.setPointSizeF(9.5);
    document.setDefaultFont(police);
    document.setDefaultStyleSheet(QString("body { color: %1; } a { color: %1; }").arg(encre));
    document.addResource(QTextDocument::ImageResource, QUrl("cashflood://patrimoine.png"), courbePatrimoine(mois));

    QString html = "<html><body>";
    const QString saut = "<div style=\"page-break-before:always\"></div>";
    html += entete(mois);
    html += sommaire();
    html += saut + essentiel(mois) + patrimoine(mois);
    html += saut + categories(mois) + grossesDepenses(mois);
    html += saut + budgets(mois) + comptes(mois) + aVenir(mois);
    html += saut + lexique();
    html += "</body></html>";
    document.setHtml(html);
}

bool RapportMensuel::exporterPdf(const QDate &mois, const QString &chemin)
{
    const double millimetre = 72.0 / 25.4;
    const double hauteurPapier = 297 * millimetre;
    const QSizeF page = taillePage();

    QTextDocument document;
    construire(document, mois);
    document.setPageSize(page);
    const int nombrePages = document.pageCount();

    // Position de chaque ancre, pour les renvois du sommaire (en points depuis le bas de la page)
    QMap<QString, Destination> destinations;
    for (QTextBlock bloc = document.begin(); bloc.isValid(); bloc = bloc.next()) {
        for (QTextBlock::iterator f = bloc.begin(); !f.atEnd(); ++f) {
            for (const QString &ancre : f.fragment().charFormat().anchorNames()) {
                const double y = document.documentLayout()->blockBoundingRect(bloc).top();
                Destination d;
                d.page = int(y / page.height());
                d.hauteur = hauteurPapier - marge * millimetre - (y - d.page * page.height()) + 6;
                destinations.insert(ancre, d);
            }
        }
    }

    // Le fichier n'est complet qu'à la destruction de l'écrivain : il vit dans ce bloc
    {
        QPdfWriter pdf(chemin);
        pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setPageMargins(QMarginsF(marge, marge, marge, margeBas), QPageLayout::Millimeter);
        pdf.setResolution(300);
        pdf.setTitle("Cashflood, rapport de " + Format::mois(mois));
        pdf.setCreator("Cashflood");
        const double echelle = pdf.resolution() / 72.0;   // tout se mesure en points

        QPainter peintre;
        if (!peintre.begin(&pdf)) {
            m_erreur = "Impossible d'écrire le fichier PDF. Est-il ouvert dans un autre programme ?";
            return false;
        }
        for (int i = 0; i < nombrePages; i++) {
            if (i > 0)
                pdf.newPage();
            peintre.save();
            peintre.scale(echelle, echelle);
            dessinerPage(peintre, document, i, mois);
            peintre.restore();
        }
        peintre.end();
    }

    return LiensPdf::rendreInternes(chemin, destinations, &m_erreur);
}

QSizeF RapportMensuel::taillePage()
{
    // A4 moins les marges, en points, moins la place du pied de page
    const double millimetre = 72.0 / 25.4;
    return QSizeF(210 * millimetre - 2 * marge * millimetre,
                  297 * millimetre - (marge + margeBas) * millimetre - hauteurPied);
}

void RapportMensuel::dessinerPage(QPainter &peintre, QTextDocument &document, int index, const QDate &mois) const
{
    const QSizeF page = taillePage();
    peintre.save();
    peintre.translate(0, -index * page.height());
    QAbstractTextDocumentLayout::PaintContext contexte;
    contexte.clip = QRectF(0, index * page.height(), page.width(), page.height());
    peintre.setClipRect(contexte.clip);
    document.documentLayout()->draw(&peintre, contexte);
    peintre.restore();

    // Pied de page : le titre à gauche, le numéro à droite
    // En unités du dessin, qui sont des points : une taille en points serait agrandie deux fois
    QFont police("Outfit");
    police.setPixelSize(8);
    peintre.setFont(police);
    peintre.setPen(QColor(bordure));
    peintre.drawLine(QPointF(0, page.height() + 6), QPointF(page.width(), page.height() + 6));
    peintre.setPen(QColor(gris));
    const QRectF zone(0, page.height() + 9, page.width(), hauteurPied - 9);
    peintre.drawText(zone, Qt::AlignLeft | Qt::AlignVCenter, "Cashflood, rapport de " + Format::mois(mois));
    peintre.drawText(zone, Qt::AlignRight | Qt::AlignVCenter,
                     QString("Page %1 sur %2").arg(index + 1).arg(document.pageCount()));
}
