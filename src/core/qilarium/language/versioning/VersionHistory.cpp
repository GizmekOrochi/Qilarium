/**
 * @file VersionHistory.cpp
 * @brief Append-only history. Merge deltas are expressed relative to the first parent.
 */
#include <qilarium/language/definition/LanguageBuilder.hpp>
#include <qilarium/language/versioning/VersionHistory.hpp>
#include <qilarium/language/versioning/DependencyGraph.hpp>
#include <set>

namespace qilarium::language {

VersionHistory::VersionHistory(LanguageDefinition root) : root_{std::move(root)} {
    rootRules_ = LanguageBuilder::materialize(0, root_);
    versions_.emplace(0, LanguageVersion{0, {}, {}});
}

VersionId VersionHistory::root() const noexcept {
    return 0;
}

const LanguageVersion &VersionHistory::get(VersionId id) const {
    auto it{versions_.find(id)};
    if (it == versions_.end()) {
        throw std::out_of_range("Unknown version V" + std::to_string(id));
    }
    return it->second;
}

Feature VersionHistory::resolve(VersionId id, std::string_view feature) const {
    while (id != root()) {
        auto &current{get(id)};
        for (auto &change : current.delta) {
            if (change.id != feature) {
                continue;
            }
            if (change.replacement) {
                return *change.replacement;
            }
            throw std::out_of_range("Removed feature " + change.id);
        }
        id = current.parents.front();
    }
    return root_.get(feature);
}

LanguageDefinition VersionHistory::resolve(VersionId id) const {
    if (!id) {
        return root_;
    }
    auto result{root_.features()};
    std::set<FeatureId> seen{};
    while (id) {
        auto &version{get(id)};
        for (auto &change : version.delta) {
            if (!seen.insert(change.id).second) {
                continue;
            }
            if (change.replacement) {
                result[change.id] = *change.replacement;
            } else {
                result.erase(change.id);
            }
        }
        id = version.parents.front();
    }
    return LanguageDefinition{std::move(result)};
}

VersionHistory::Stamps VersionHistory::stamps(VersionId id) const {
    Stamps result{};
    while (id) {
        auto &version{get(id)};
        auto origins{imports_.find(id)};
        for (auto &change : version.delta) {
            result.try_emplace(change.id, origins == imports_.end() ? id : origins->second.at(change.id));
        }
        id = version.parents.front();
    }
    return result;
}

TypeRevision VersionHistory::revision(VersionId id, std::string_view name) const {
    return identify(id, name, stamps(id), nullptr, {});
}

TypeRevision VersionHistory::identify(VersionId id, std::string_view name, Stamps dates,
                                      const LanguageDefinition *candidate, const std::vector<VersionId> &parents) const {
    const std::string key{name};
    std::set<FeatureId> visited{};
    std::vector<FeatureId> todo{key};
    VersionId introduced{0};
    while (!todo.empty()) {
        auto item{std::move(todo.back())};
        todo.pop_back();
        if (!visited.insert(item).second) {
            continue;
        }
        auto feature{candidate ? candidate->get(item) : resolve(id, item)};
        introduced = std::max(introduced, dates[item]);
        todo.insert(todo.end(), feature.dependencies.begin(), feature.dependencies.end());
    }
    // A merge can create a combination of field revisions that never coexisted
    // under either parent. Its type is introduced by that merge, not by the
    // latest field edit in isolation.
    if ((!imports_.empty() || parents.size() > 1) && introduced && introduced < id) {
        auto matches{[&](VersionId ancestor) {
            auto other{stamps(ancestor)};
            for (auto &dep : visited) {
                if (dates.at(dep) != other[dep]) {
                    return false;
                }
            }
            return true;
        }};
        if (!matches(introduced)) {
            std::set<VersionId> seen{};
            auto pending{candidate ? parents : std::vector<VersionId>{id}};
            auto first{id};
            while (!pending.empty()) {
                auto candidate{pending.back()};
                pending.pop_back();
                if (candidate < introduced || !seen.insert(candidate).second || !matches(candidate)) {
                    continue;
                }
                first = std::min(first, candidate);
                auto &parents{get(candidate).parents};
                pending.insert(pending.end(), parents.begin(), parents.end());
            }
            introduced = first;
        }
    }
    return {introduced, key, key};
}

std::shared_ptr<const PreparedLanguage> VersionHistory::prepare(VersionId id) const {
    if (!id) {
        return rootRules_;
    }
    get(id);
    if (auto result{cache_[id].lock()}) {
        return result;
    }
    auto result{LanguageBuilder::materialize(id, resolve(id), [&](std::string_view name) {
        return "V" + std::to_string(revision(id, name).introducedIn) + "::" + std::string(name);
    })};
    cache_[id] = result;
    return result;
}

VersionId VersionHistory::commit(std::vector<VersionId> parents, LanguageDelta delta, Stamps origins) {
    if (publishing_) {
        throw std::logic_error("Reentrant version publication");
    }
    publishing_ = true;

    struct Reset {
        bool &busy;

        ~Reset() {
            busy = false;
        }
    } reset{publishing_};

    auto next{resolve(parents.front()).features()};
    std::set<FeatureId> seen{};
    for (auto &change : delta) {
        if (change.id.empty() || !seen.insert(change.id).second) {
            throw std::invalid_argument("Invalid or repeated feature change " + change.id);
        }
        if (change.replacement) {
            next[change.id] = *change.replacement;
        } else if (!next.erase(change.id)) {
            // A merge may carry a tombstone for an addition absent on the left.
            if (parents.size() == 1) {
                throw std::out_of_range("Missing feature " + change.id);
            }
        }
    }
    LanguageDefinition candidate{std::move(next)};
    // Use the very same dependency stamps as revision(), without publishing the candidate.
    std::optional<Stamps> dates{};
    auto prepared{LanguageBuilder::materialize(next_, candidate, [&](std::string_view name) {
        if (!dates) {
            dates = stamps(parents.front());
            for (const auto &change : delta) {
                (*dates)[change.id] = parents.size() == 1 ? next_ : origins.at(change.id);
            }
        }
        auto type{identify(next_, name, *dates, &candidate, parents)};
        return "V" + std::to_string(type.introducedIn) + "::" + type.name;
    })};
    for (auto &change : delta) {
        if (change.replacement) {
            change.replacement = candidate.get(change.id);
        }
    }
    // No installation callback can observe a partially published version.
    try {
        if (parents.size() == 2) {
            imports_.emplace(next_, std::move(origins));
        }
        cache_.emplace(next_, prepared);
        versions_.emplace(next_, LanguageVersion{next_, std::move(parents), std::move(delta)});
    } catch (...) {
        imports_.erase(next_);
        cache_.erase(next_);
        throw;
    }
    latest_ = std::move(prepared);
    return next_++;
}

namespace {

template <class T>
bool equalSetting(const std::any &a, const std::any &b) {
    auto *l{std::any_cast<T>(&a)};
    auto *r{std::any_cast<T>(&b)};
    return l && r && *l == *r;
}

} // namespace

/**
 * @brief Repeated edits of the same standard definition share compiled rules only.
 * They still get independent revision ids, provenance and interpretation records.
 */
VersionId
VersionHistory::edit(VersionId parent, std::string key, std::string property, std::any value, Feature feature) {
    if (publishing_) {
        throw std::logic_error("Reentrant version publication");
    }
    if (root_.standard_ && parent == root() && lastEdit_ && lastEdit_->result == next_ - 1 &&
        lastEdit_->parent == parent && lastEdit_->feature == key && lastEdit_->property == property) {
        const auto &prior{lastEdit_->value};
        if (equalSetting<std::size_t>(prior, value) || equalSetting<int>(prior, value) ||
            equalSetting<bool>(prior, value) || equalSetting<std::string>(prior, value)) {
            auto rules{std::shared_ptr<const PreparedLanguage>(new PreparedLanguage(next_, *latest_))};
            auto version{get(lastEdit_->result)};
            version.id = next_;
            cache_.emplace(next_, rules);
            try {
                versions_.emplace(next_, std::move(version));
            } catch (...) {
                cache_.erase(next_);
                throw;
            }
            latest_ = std::move(rules);
            lastEdit_->result = next_;
            return next_++;
        }
    }
    auto result{fork(parent, {{key, std::move(feature)}})};
    if (root_.standard_ && parent == root()) {
        lastEdit_ = Edit{parent, std::move(key), std::move(property), std::move(value), result};
    }
    return result;
}

VersionId VersionHistory::fork(VersionId parent, LanguageDelta delta) {
    return commit({parent}, std::move(delta), {});
}

VersionId VersionHistory::merge(VersionId left, VersionId right) {
    auto first{stamps(left)};
    auto second{stamps(right)};
    auto incoming{resolve(right)};
    LanguageDelta delta{};
    Stamps origins{};
    for (auto &[key, date] : second) {
        if (first[key] >= date) {
            continue;
        }
        origins[key] = date;
        auto it{incoming.features().find(key)};
        if (it == incoming.features().end()) {
            delta.push_back({key, std::nullopt});
        } else {
            delta.push_back({key, it->second});
        }
    }
    return commit({left, right}, std::move(delta), std::move(origins));
}

} // namespace qilarium::language
