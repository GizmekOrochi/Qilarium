/**
 * @file Value.hpp
 * @brief Représentation et accès aux données manipulées par les gestionnaires de l’AST.
 */
#pragma once

#include <stdexcept>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace qilarium::runtime {

class Value;

/// @brief Séquence ordonnée de valeurs, éventuellement hétérogènes.
using Array = std::vector<Value>;

/// @brief Propriétés nommées d’un objet, sans ordre d’itération imposé.
using Object = std::unordered_map<std::string, Value>;

/**
 * @brief Valeur autonome dont l’alternative active détermine les accès autorisés.
 *
 * Les chaînes et les collections appartiennent à la valeur. Une copie duplique
 * leur contenu. Les fabriques de scalaires permettent de construire directement
 * le résultat d’un gestionnaire sans passer par une allocation dynamique.
 */
class Value {
public:
    /// @brief Stockage public des valeurs. La première alternative représente @c void.
    using Data = std::variant<std::monostate, int, double, bool, std::string, Array, Object, std::int64_t>;

    /// @brief Construit la valeur @c void.
    Value() noexcept = default;
    ~Value();
    Value(const Value &) = default;
    Value(Value &&) = default;
    Value &operator=(const Value &) = default;
    Value &operator=(Value &&) = default;

    /**
     * @brief Prend possession d’une alternative, y compris d’une collection imbriquée.
     * @param data Stockage à déplacer dans la valeur.
     */
    explicit Value(Data data) noexcept;

    /**
     * @brief Construit un entier sans promotion numérique.
     * @param value Entier natif.
     * @return Valeur lisible par asInt() et asFloat().
     */
    static Value integer(int value) noexcept {
        return Value{std::in_place, value};
    }

    /// Keep narrow values compatible with all existing integer handlers.
    static Value integer64(std::int64_t value) noexcept {
        if (value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max()) {
            return integer(static_cast<int>(value));
        }
        return Value{std::in_place, value};
    }

    /// Read either integer representation without a narrowing conversion.
    std::int64_t asInt64() const {
        if (const auto *n{std::get_if<std::int64_t>(&data_)}) {
            return *n;
        }
        return asInt();
    }

    /// Non-owning access for language bindings. Invalidated by reassignment.
    const Data &data() const noexcept {
        return data_;
    }

    /**
     * @brief Construit un flottant en double précision.
     * @param value Nombre à conserver, y compris une valeur non finie.
     * @return Valeur lisible par asFloat().
     */
    static Value floating(double value) noexcept {
        return Value{std::in_place, value};
    }

    /**
     * @brief Conserve le type booléen de l’argument.
     * @param value État logique.
     * @return Valeur lisible par asBool().
     */
    static Value boolean(bool value) noexcept {
        return Value{std::in_place, value};
    }

    /**
     * @brief Transfère les octets d’une chaîne sans les interpréter.
     * @param value Texte pouvant contenir des octets nuls.
     * @return Valeur propriétaire du texte.
     */
    static Value string(std::string value) noexcept {
        return Value{std::in_place, std::move(value)};
    }

    /**
     * @brief Représente l’absence de résultat d’une expression.
     * @return Valeur contenant un @c std::monostate.
     */
    static Value voidValue() noexcept {
        return {};
    }

    /**
     * @brief Extrait un entier sans arrondir ni convertir les booléens.
     * @return Entier stocké.
     * @throws std::runtime_error Si l’alternative active diffère de @c int.
     */
    int asInt() const {
        if (const auto *value{std::get_if<int>(&data_)}) {
            return *value;
        }
        throw std::runtime_error("Value::asInt: value is not int");
    }

    /**
     * @brief Lit les deux représentations numériques du runtime.
     * @return Flottant stocké ou entier promu en @c double.
     * @throws std::runtime_error Si la valeur n’est ni un entier ni un flottant.
     */
    double asFloat() const {
        if (auto *n{std::get_if<std::int64_t>(&data_)}) {
            return static_cast<double>(*n);
        }
        if (const auto *value{std::get_if<double>(&data_)}) {
            return *value;
        }
        if (const auto *value{std::get_if<int>(&data_)}) {
            return static_cast<double>(*value);
        }
        throw std::runtime_error("Value::asFloat: value is not float");
    }

    /**
     * @brief Extrait un booléen en vérifiant son type exact.
     * @return Booléen stocké.
     * @throws std::runtime_error Si l’alternative active diffère de @c bool.
     * @see truthy()
     */
    bool asBool() const {
        if (const auto *value{std::get_if<bool>(&data_)}) {
            return *value;
        }
        throw std::runtime_error("Value::asBool: value is not bool");
    }

    /**
     * @brief Interprète la valeur dans une condition.
     * @return Faux pour @c void, le booléen faux, les zéros et la chaîne vide.
     *         Les collections, même vides, et les flottants NaN sont vrais.
     */
    bool truthy() const noexcept {
        if (auto *n{std::get_if<std::int64_t>(&data_)}) {
            return *n != 0;
        }
        if (const auto *value{std::get_if<bool>(&data_)}) {
            return *value;
        }
        if (const auto *value{std::get_if<int>(&data_)}) {
            return *value != 0;
        }
        if (const auto *value{std::get_if<double>(&data_)}) {
            return *value != 0.0;
        }
        if (const auto *value{std::get_if<std::string>(&data_)}) {
            return !value->empty();
        }
        return !std::holds_alternative<std::monostate>(data_);
    }

    /**
     * @brief Formate la valeur pour l’affichage dans le langage.
     * @return Texte brut des chaînes, décimales de std::to_string pour les
     *         flottants et contenu récursif des collections dans leur ordre d’itération.
     */
    std::string toString() const;

private:
    /**
     * @brief Construit directement l’alternative choisie par une fabrique, sans variant temporaire.
     * @tparam T Type du scalaire ou de la chaîne transmis par la fabrique.
     * @param value Donnée directement transmise au constructeur du stockage.
     */
    template <class T>
    Value(std::in_place_t, T &&value) noexcept : data_{std::forward<T>(value)} {}

    /**
     * @brief Écrit dans le tampon partagé par toutes les valeurs imbriquées.
     * @param[in,out] output Préfixe auquel ajouter la représentation courante.
     */
    void appendTo(std::string &output) const;

    Data data_{}; ///< Alternative possédée par cette valeur.
};

} // namespace qilarium::runtime
