#include "LiensPdf.h"
#include <QByteArray>
#include <QFile>
#include <QList>
#include <QRegularExpression>

namespace {

bool echouer(QString *erreur, const QString &message)
{
    if (erreur)
        *erreur = message;
    return false;
}

QByteArray entreeXref(qint64 position)
{
    return QByteArray::number(position).rightJustified(10, '0') + " 00000 n \n";
}

} // namespace

bool LiensPdf::rendreInternes(const QString &chemin, const QMap<QString, Destination> &destinations,
                              QString *erreur)
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly))
        return echouer(erreur, "Lecture du PDF impossible : " + fichier.errorString());
    QByteArray pdf = fichier.readAll();
    fichier.close();

    // 1. Chaque lien "#ancre" devient un renvoi vers la destination du même nom, à longueur égale
    const QRegularExpression lien("/S /URI\\s*/URI \\(#([A-Za-z0-9_]+)\\)");
    // La taille est donnée : un PDF contient des octets nuls, où la conversion s'arrêterait sinon
    QString texte = QString::fromLatin1(pdf.constData(), pdf.size());
    QRegularExpressionMatchIterator it = lien.globalMatch(texte);
    QList<QRegularExpressionMatch> trouves;
    while (it.hasNext())
        trouves << it.next();
    for (int i = trouves.size() - 1; i >= 0; i--) {
        const QRegularExpressionMatch &m = trouves[i];
        QByteArray nouveau = "/S /GoTo /D /" + m.captured(1).toLatin1();
        if (nouveau.size() > m.capturedLength())
            continue;
        nouveau += QByteArray(m.capturedLength() - nouveau.size(), ' ');
        pdf.replace(m.capturedStart(), m.capturedLength(), nouveau);
    }
    texte = QString::fromLatin1(pdf.constData(), pdf.size());

    // 2. Les pages dans l'ordre, lues dans l'objet /Pages
    const QRegularExpression racine("/Root (\\d+) 0 R");
    const QRegularExpressionMatch mRacine = racine.match(texte, texte.lastIndexOf("trailer"));
    const QRegularExpression debutXref("startxref\\s+(\\d+)");
    const QRegularExpressionMatch mXref = debutXref.match(texte, texte.lastIndexOf("startxref"));
    const QRegularExpression taille("/Size (\\d+)");
    const QRegularExpressionMatch mTaille = taille.match(texte, texte.lastIndexOf("trailer"));
    const QRegularExpression info("/Info (\\d+) 0 R");
    const QRegularExpressionMatch mInfo = info.match(texte, texte.lastIndexOf("trailer"));
    if (!mRacine.hasMatch() || !mXref.hasMatch() || !mTaille.hasMatch())
        return echouer(erreur, "Structure du PDF inattendue.");

    const QString numeroRacine = mRacine.captured(1);
    const QRegularExpression catalogue("(?<!\\d)" + numeroRacine + " 0 obj\\s*<<(.*?)>>\\s*endobj",
                                       QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch mCatalogue = catalogue.match(texte);
    if (!mCatalogue.hasMatch())
        return echouer(erreur, "Catalogue du PDF introuvable.");
    const QRegularExpression pages("/Type /Pages\\s*/Kids\\s*\\[([^\\]]*)\\]");
    const QRegularExpressionMatch mPages = pages.match(texte);
    if (!mPages.hasMatch())
        return echouer(erreur, "Liste des pages introuvable.");
    QStringList refPages;
    QRegularExpressionMatchIterator itPages = QRegularExpression("(\\d+) 0 R").globalMatch(mPages.captured(1));
    while (itPages.hasNext())
        refPages << itPages.next().captured(1) + " 0 R";

    // 3. Mise à jour incrémentale : un dictionnaire des destinations et un catalogue qui le désigne
    const int numeroDests = mTaille.captured(1).toInt();
    QByteArray ajout = "\n";
    const qint64 positionDests = pdf.size() + ajout.size();
    ajout += QByteArray::number(numeroDests) + " 0 obj\n<<\n";
    for (auto d = destinations.constBegin(); d != destinations.constEnd(); ++d) {
        if (d.value().page < 0 || d.value().page >= refPages.size())
            continue;
        ajout += "/" + d.key().toLatin1() + " [" + refPages[d.value().page].toLatin1() + " /XYZ 0 "
                 + QByteArray::number(d.value().hauteur, 'f', 2) + " null]\n";
    }
    ajout += ">>\nendobj\n";

    const qint64 positionCatalogue = pdf.size() + ajout.size();
    ajout += numeroRacine.toLatin1() + " 0 obj\n<<" + mCatalogue.captured(1).trimmed().toLatin1()
             + "\n/Dests " + QByteArray::number(numeroDests) + " 0 R\n>>\nendobj\n";

    const qint64 positionXref = pdf.size() + ajout.size();
    ajout += "xref\n0 1\n0000000000 65535 f \n";
    ajout += numeroRacine.toLatin1() + " 1\n" + entreeXref(positionCatalogue);
    ajout += QByteArray::number(numeroDests) + " 1\n" + entreeXref(positionDests);
    ajout += "trailer\n<<\n/Size " + QByteArray::number(numeroDests + 1) + "\n/Root " + numeroRacine.toLatin1()
             + " 0 R\n";
    if (mInfo.hasMatch())
        ajout += "/Info " + mInfo.captured(1).toLatin1() + " 0 R\n";
    ajout += "/Prev " + mXref.captured(1).toLatin1() + "\n>>\nstartxref\n" + QByteArray::number(positionXref)
             + "\n%%EOF\n";

    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return echouer(erreur, "Écriture du PDF impossible : " + fichier.errorString());
    fichier.write(pdf);
    fichier.write(ajout);
    return true;
}
