#include "FiltreTransaction.h"
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

QString FiltreTransaction::clauseWhere() const
{
    QStringList conditions;

    if (compteId > 0)
        conditions << "compte_id = :compteId";

    if (categorieId > 0)
        conditions << "categorie_id = :categorieId";

    if (!categorieIds.isEmpty()) {
        QStringList marqueurs;
        for (int i = 0; i < categorieIds.size(); i++)
            marqueurs << ":cat" + QString::number(i);
        conditions << "categorie_id IN (" + marqueurs.join(", ") + ")";
    }

    if (type >= 0)
        conditions << "type = :type";

    // Les dates sont stockées en texte AAAA-MM-JJ, l'ordre alphabétique est donc l'ordre des dates
    if (dateDebut.isValid())
        conditions << "date >= :dateDebut";
    if (dateFin.isValid())
        conditions << "date <= :dateFin";

    if (montantMin >= 0)
        conditions << "montant >= :montantMin";
    if (montantMax >= 0)
        conditions << "montant <= :montantMax";

    if (!texte.trimmed().isEmpty())
        conditions << "description LIKE :texte";

    // Un virement déplace de l'argent sans en gagner ni en dépenser
    if (sansVirements)
        conditions << "categorie_id NOT IN (SELECT id FROM categorie WHERE interne = 1)";

    if (conditions.isEmpty())
        return "";
    return " WHERE " + conditions.join(" AND ");
}

void FiltreTransaction::lierValeurs(QSqlQuery &requete) const
{
    if (compteId > 0)
        requete.bindValue(":compteId", compteId);

    if (categorieId > 0)
        requete.bindValue(":categorieId", categorieId);

    for (int i = 0; i < categorieIds.size(); i++)
        requete.bindValue(":cat" + QString::number(i), categorieIds[i]);

    if (type >= 0)
        requete.bindValue(":type", type);

    if (dateDebut.isValid())
        requete.bindValue(":dateDebut", dateDebut.toString(Qt::ISODate));
    if (dateFin.isValid())
        requete.bindValue(":dateFin", dateFin.toString(Qt::ISODate));

    if (montantMin >= 0)
        requete.bindValue(":montantMin", montantMin);
    if (montantMax >= 0)
        requete.bindValue(":montantMax", montantMax);

    if (!texte.trimmed().isEmpty())
        requete.bindValue(":texte", "%" + texte.trimmed() + "%");
}
