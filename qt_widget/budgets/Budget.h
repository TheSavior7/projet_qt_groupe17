#ifndef BUDGET_H
#define BUDGET_H
#include <QString>
#include <QList>

class Budget
{
private:
    int id;
    QString nom;
    double plafond;
    QList<int> categorieIds;

public:
    Budget();

    bool estValide() const;
    int getId() const;
    QString getNom() const;
    double getPlafond() const;
    QList<int> getCategorieIds() const;

    void setId(int id);
    void setNom(QString nom);
    void setPlafond(double plafond);
    void setCategorieIds(QList<int> categorieIds);
};

#endif // BUDGET_H
