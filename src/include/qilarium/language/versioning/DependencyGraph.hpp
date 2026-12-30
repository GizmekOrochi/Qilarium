/**
 * @file DependencyGraph.hpp
 * @brief Computes installation order and transitive invalidation.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_DEPENDENCYGRAPH_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_DEPENDENCYGRAPH_HPP

#include "../definition/LanguageDefinition.hpp"

namespace qilarium::language {

/**
 * @class DependencyGraph
 * @brief Computes installation order and transitive invalidation.
 */
class DependencyGraph {
public:
    explicit DependencyGraph(const LanguageDefinition &definition);

    /**
     * @brief Return a deterministic prerequisite-first installation order.
     */
    std::vector<FeatureId> order() const;

    /**
     * @brief Return the change and all its transitive dependents in installation order.
     */
    std::vector<FeatureId> affected(const FeatureId &changed) const;

private:
    std::map<FeatureId, std::vector<FeatureId>> dependencies_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_VERSIONING_DEPENDENCYGRAPH_HPP
