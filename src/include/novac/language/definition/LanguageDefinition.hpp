// Immutable published set of language contributions.
#pragma once
#include "Feature.hpp"
#include <map>
#include <string_view>

namespace novac::language {
/// Immutable published set of language contributions.
class LanguageDefinition {
public:
    using Features = std::map<FeatureId, Feature, std::less<>>;
    explicit LanguageDefinition(Features features);
    const Features& features() const noexcept;
    const Feature& get(std::string_view id) const;
private:
    Features features_;
};
} // namespace novac::language
