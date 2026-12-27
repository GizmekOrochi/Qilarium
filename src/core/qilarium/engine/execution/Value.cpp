/**
 * @file Value.cpp
 * @brief Formatage des valeurs dans une chaîne unique, y compris pour les objets imbriqués.
 */
#include "qilarium/engine/execution/Value.hpp"

#include <charconv>
#include <limits>
#include <utility>

namespace qilarium::runtime {

/// @details Le type actif est celui du stockage fourni, sans conversion des collections.
Value::~Value() = default;

Value::Value(Data data) noexcept : data_{std::move(data)} {}

/// @details Chaque appel possède son propre tampon. Aucun état de formatage n’est partagé.
std::string Value::toString() const {
    std::string output;
    appendTo(output);
    return output;
}

/// @details Les descendants alimentent le même texte pour éviter de recopier chaque sous-arbre.
void Value::appendTo(std::string &output) const {
    if (const auto *number = std::get_if<int>(&data_)) {
        // digits10 exclut le chiffre de tête éventuel et le signe de INT_MIN.
        char digits[std::numeric_limits<int>::digits10 + 2];
        const auto end = std::to_chars(digits, digits + sizeof digits, *number).ptr;
        output.append(digits, end);
    } else if (const auto *wide = std::get_if<std::int64_t>(&data_)) {
        output += std::to_string(*wide);
    } else if (const auto *decimal = std::get_if<double>(&data_)) {
        output += std::to_string(*decimal);
    } else if (const auto *flag = std::get_if<bool>(&data_)) {
        output += *flag ? "true" : "false";
    } else if (const auto *text = std::get_if<std::string>(&data_)) {
        output += *text;
    } else if (const auto *items = std::get_if<Array>(&data_)) {
        output += '[';
        bool first = true;
        for (const auto &item : *items) {
            if (!first) {
                output += ", ";
            }
            first = false;
            item.appendTo(output);
        }
        output += ']';
    } else if (const auto *properties = std::get_if<Object>(&data_)) {
        output += '{';
        bool first = true;
        for (const auto &[name, value] : *properties) {
            if (!first) {
                output += ", ";
            }
            first = false;
            output += name;
            output += ": ";
            value.appendTo(output);
        }
        output += '}';
    } else {
        output += "void";
    }
}

} // namespace qilarium::runtime
