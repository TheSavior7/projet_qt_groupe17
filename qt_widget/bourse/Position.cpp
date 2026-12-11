#include "Position.h"

bool Position::setQuantite(double valeur)
{
    if (valeur <= 0)
        return false;
    quantite = valeur;
    return true;
}

bool Position::setPrixAchat(double valeur)
{
    if (valeur <= 0)
        return false;
    prixAchat = valeur;
    return true;
}

bool Position::setFrais(double valeur)
{
    if (valeur < 0)
        return false;
    frais = valeur;
    return true;
}
