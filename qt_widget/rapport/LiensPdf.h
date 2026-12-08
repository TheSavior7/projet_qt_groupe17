#ifndef LIENSPDF_H
#define LIENSPDF_H
#include <QMap>
#include <QString>

// Où mène un renvoi : une page (de 0 à n-1) et une hauteur, en points depuis le bas de la page
struct Destination
{
    int page = 0;
    double hauteur = 0;
};

// Qt écrit un lien vers une ancre du document comme une adresse web (#ancre),
// que les lecteurs PDF ne savent pas suivre. Cette classe reprend le fichier écrit
// et en fait de vrais renvois internes : chaque lien du sommaire ouvre sa page.
//
// Le fichier n'est pas réécrit : les liens sont remplacés à longueur égale, et les
// destinations sont ajoutées à la fin, comme le permet la mise à jour incrémentale du format PDF.
class LiensPdf
{
public:
    static bool rendreInternes(const QString &chemin, const QMap<QString, Destination> &destinations,
                               QString *erreur = nullptr);
};

#endif // LIENSPDF_H
