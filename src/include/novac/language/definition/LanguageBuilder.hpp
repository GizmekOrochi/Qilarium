// Validates dependencies and installs contributions in dependency order.
#pragma once
#include "LanguageDefinition.hpp"
#include "PreparedLanguage.hpp"

namespace novac::language {
/// Validates dependencies and installs contributions in dependency order.
class LanguageBuilder {
public:
    LanguageBuilder& add(Feature feature);
    LanguageBuilder& remove(std::string_view id);
    LanguageDefinition build() const;
    static std::shared_ptr<const PreparedLanguage> materialize(VersionId version, const LanguageDefinition& definition);
private:
    LanguageDefinition::Features features_;
};
} // namespace novac::language
