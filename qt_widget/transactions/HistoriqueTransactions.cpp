#include "HistoriqueTransactions.h"

HistoriqueTransactions::Identite HistoriqueTransactions::identite(int id)
{
    auto trouvee = m_identites.find(id);
    if (trouvee != m_identites.end())
        return trouvee.value();
    Identite nouvelle = std::make_shared<int>(id);
    m_identites.insert(id, nouvelle);
    return nouvelle;
}

void HistoriqueTransactions::renommer(const Identite &identite, int nouvelId)
{
    m_identites.remove(*identite);
    *identite = nouvelId;
    m_identites.insert(nouvelId, identite);
}

void HistoriqueTransactions::enregistrer(const Action &action)
{
    m_passe.append(action);
    if (m_passe.size() > TAILLE_MAX)
        m_passe.removeFirst();
    m_futur.clear();   // une nouvelle action ferme la branche de ce qui avait été annulé
}

bool HistoriqueTransactions::annuler(QString *libelle)
{
    if (m_passe.isEmpty())
        return false;
    Action action = m_passe.takeLast();
    if (libelle)
        *libelle = action.libelle;
    if (!action.annuler())
        return false;
    m_futur.append(action);
    return true;
}

bool HistoriqueTransactions::retablir(QString *libelle)
{
    if (m_futur.isEmpty())
        return false;
    Action action = m_futur.takeLast();
    if (libelle)
        *libelle = action.libelle;
    if (!action.retablir())
        return false;
    m_passe.append(action);
    return true;
}

void HistoriqueTransactions::vider()
{
    m_passe.clear();
    m_futur.clear();
    m_identites.clear();
}
