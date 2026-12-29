/// @file DependencyGraph.hpp
/// @brief Computes installation order and transitive invalidation.
#pragma once

#include "../definition/LanguageDefinition.hpp"

namespace qilarium::language {

/// Computes installation order and transitive invalidation.
class DependencyGraph {
public:
    explicit DependencyGraph(const LanguageDefinition &definition);

    /// Return a deterministic prerequisite-first installation order.
    std::vector<FeatureId> order() const;

    /// Return the change and all its transitive dependents in installation order.
    std::vector<FeatureId> affected(const FeatureId &changed) const;

private:
    std::map<FeatureId, std::vector<FeatureId>> dependencies_{};
};

} // namespace qilarium::language
