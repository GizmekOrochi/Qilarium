/**
 * @file DependencyGraph.cpp
 * @brief Deterministic installation and invalidation, including diamond dependencies.
 */
#include <qilarium/language/versioning/DependencyGraph.hpp>
#include <set>

namespace qilarium::language {

DependencyGraph::DependencyGraph(const LanguageDefinition &definition) {
    for (auto &[id, feature] : definition.features()) {
        auto &edges{dependencies_[id]};
        for (auto &dep : feature.dependencies) {
            if (!definition.features().contains(dep)) {
                throw std::invalid_argument(id + " requires missing feature " + dep);
            }
            edges.push_back(dep);
        }
    }
}

std::vector<FeatureId> DependencyGraph::order() const {
    std::vector<FeatureId> result{};
    std::map<FeatureId, std::size_t> pending{};
    std::map<FeatureId, std::vector<FeatureId>> users{};
    for (auto &[id, deps] : dependencies_) {
        pending[id] = deps.size();
        if (deps.empty()) {
            result.push_back(id);
        }
        for (auto &dep : deps) {
            users[dep].push_back(id);
        }
    }
    for (std::size_t i{}; i < result.size(); ++i) {
        for (auto &user : users[result[i]]) {
            if (!--pending[user]) {
                result.push_back(user);
            }
        }
    }
    if (result.size() != dependencies_.size()) {
        throw std::invalid_argument("Language dependency cycle");
    }
    return result;
}

std::vector<FeatureId> DependencyGraph::affected(const FeatureId &changed) const {
    if (!dependencies_.contains(changed)) {
        throw std::out_of_range("Unknown feature " + changed);
    }
    std::set<FeatureId> dirty{changed};
    std::vector<FeatureId> result{};
    for (auto &id : order()) {
        for (auto &dep : dependencies_.at(id)) {
            if (dirty.contains(dep)) {
                dirty.insert(id);
            }
        }
        if (dirty.contains(id)) {
            result.push_back(id);
        }
    }
    return result;
}

} // namespace qilarium::language
