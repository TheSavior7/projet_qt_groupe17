#ifndef HISTORIQUETRANSACTIONS_H
#define HISTORIQUETRANSACTIONS_H

#include <QHash>
#include <QList>
#include <QString>
#include <functional>
#include <memory>

// Annuler et rétablir (Ctrl+Z, Ctrl+Y) les ajouts, modifications et suppressions de transactions.
// Une transaction supprimée puis remise change d'identifiant : chaque transaction suivie porte donc
// une identité partagée, mise à jour à chaque recréation, que toutes les actions qui la concernent lisent.
class HistoriqueTransactions
{
public:
    struct Action
    {
        QString libelle;                  // Suppression de Loyer, par exemple
        std::function<bool()> annuler;
        std::function<bool()> retablir;
    };

    using Identite = std::shared_ptr<int>;

    Identite identite(int id);            // la même pour un identifiant tant qu'il vit
    void renommer(const Identite &identite, int nouvelId);

    void enregistrer(const Action &action);
    bool annuler(QString *libelle = nullptr);
    bool retablir(QString *libelle = nullptr);
    bool peutAnnuler() const { return !m_passe.isEmpty(); }
    bool peutRetablir() const { return !m_futur.isEmpty(); }
    void vider();                          // après une réinitialisation ou une restauration

private:
    static const int TAILLE_MAX = 50;
    QList<Action> m_passe;
    QList<Action> m_futur;
    QHash<int, Identite> m_identites;
};

#endif // HISTORIQUETRANSACTIONS_H
