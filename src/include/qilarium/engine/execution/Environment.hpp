/**
 * @file Environment.hpp
 * @brief Propriété des variables d’une portée et recherche dans ses parents.
 */
#pragma once

#include "Value.hpp"

#include <string>
#include <unordered_map>

namespace qilarium::runtime {

/**
 * @brief Table locale de variables, reliée à une chaîne de portées empruntées.
 *
 * Chaque portée peut masquer un nom de son parent. Les adresses des valeurs
 * restent valides lors de nouvelles insertions, même si la table est réorganisée.
 * @pre Les parents doivent rester vivants, à adresse fixe et sans cycle.
 */
class Environment {
public:
    /**
     * @brief Crée une portée locale vide.
     * @param parent Portée englobante empruntée, ou @c nullptr pour la racine.
     */
    explicit Environment(Environment *parent = nullptr) noexcept : parent_{parent} {}

    /**
     * @brief Déclare une variable exclusivement dans cette portée.
     * @param name Nom local non vide.
     * @param value Valeur initiale à transférer.
     * @return Vrai après insertion, faux si ce nom existe déjà localement.
     * @throws std::runtime_error Si le nom est vide.
     */
    bool define(std::string name, Value value);

    /**
     * @brief Remplace la première variable visible portant ce nom.
     * @param name Nom à rechercher en partant de cette portée.
     * @param value Nouvelle valeur.
     * @return Faux si le nom est inconnu, sans créer de variable.
     */
    bool assign(const std::string &name, Value value);

    /**
     * @brief Recherche un emplacement modifiable dans la chaîne des parents.
     * @param name Nom exact de la variable.
     * @return Adresse empruntée jusqu’à la destruction de sa portée, ou @c nullptr.
     */
    Value *resolve(const std::string &name);

    /**
     * @brief Recherche une variable en lecture seule, sans en copier la valeur.
     * @param name Nom exact de la variable.
     * @return Adresse constante de la variable visible la plus proche, ou @c nullptr.
     */
    const Value *resolve(const std::string &name) const;

private:
    /**
     * @brief Mutualise le parcours itératif des deux variantes de resolve().
     * @tparam Scope Environment avec la qualification constante de l’appelant.
     * @param scope Première portée à examiner.
     * @param name Nom recherché.
     * @return Pointeur de même qualification vers la valeur, ou @c nullptr.
     */
    template <class Scope>
    static auto lookup(Scope *scope, const std::string &name);

    Environment *parent_{};                           ///< Lien non propriétaire vers la portée englobante.
    std::unordered_map<std::string, Value> values_{}; ///< Variables locales exclusivement.
};

} // namespace qilarium::runtime
