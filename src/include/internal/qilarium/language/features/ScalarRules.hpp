/**
 * @file ScalarRules.hpp
 * @brief Shared promotion and conversion semantics for active and historical values.
 */
#pragma once

#include "Contributions.hpp"
#include <qilarium/language/definition/PreparedLanguage.hpp>

namespace qilarium::language::detail {

using ScalarFormat = features::ScalarFormat;

struct ScalarInfo {
    ScalarFormat format{ScalarFormat::Opaque};
    std::size_t bits{};
    std::size_t fractionalBits{};
    std::shared_ptr<const PreparedLanguage> customStorage{};
    assets::types::IntegerEncoding encoding{assets::types::IntegerEncoding::TwosComplement};
    bool integral() const noexcept {
        return format == ScalarFormat::Signed || format == ScalarFormat::Unsigned || format == ScalarFormat::Character;
    }
    bool real() const noexcept { return format == ScalarFormat::Floating || format == ScalarFormat::Fixed; }
    bool numeric() const noexcept { return integral() || real() || format == ScalarFormat::Boolean; }
};

enum class ResultRole { Left, Right, Integer, Truth };

ScalarInfo scalarInfo(const assets::types::PrimitiveType &primitive);
std::optional<ResultRole> scalarResult(std::string_view op, const ScalarInfo &left, const ScalarInfo &right);
void scalarOperations(BuildContext &c, std::initializer_list<std::string_view> tokens, bool unary = false);
void scalarConversions(BuildContext &c);

} // namespace qilarium::language::detail
