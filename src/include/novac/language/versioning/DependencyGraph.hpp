// Computes installation order and transitive invalidation.
#pragma once
#include "../definition/LanguageDefinition.hpp"

namespace novac::language {
/// Computes installation order and transitive invalidation.
class DependencyGraph {
public:
    explicit DependencyGraph(const LanguageDefinition& definition);

    std::vector<FeatureId> order() const;
    std::vector<FeatureId> affected(const FeatureId& changed) const;

private:
    std::map<FeatureId, std::vector<FeatureId>> dependencies_;
};

} // namespace novac::language
