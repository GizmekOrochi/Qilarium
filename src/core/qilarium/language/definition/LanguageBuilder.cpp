/**
 * @file LanguageBuilder.cpp
 * @brief Freeze descriptors and stage each installation in an isolated engine.
 */
#include <qilarium/language/definition/LanguageBuilder.hpp>
#include <qilarium/language/versioning/DependencyGraph.hpp>

namespace qilarium::language {
namespace {

void freeze(Feature &feature) {
    if (!feature.definition || feature.definition->name().empty()) {
        throw std::invalid_argument("Missing language feature name");
    }
    feature.definition = std::make_shared<const controllers::EngineFeature>(*feature.definition);
}

} // namespace

LanguageDefinition::LanguageDefinition(Features features) : features_{std::move(features)} {
    for (auto &[name, feature] : features_) {
        freeze(feature);
        if (feature.definition->name() != name) {
            throw std::invalid_argument("Mismatched feature id " + name);
        }
    }
    DependencyGraph(*this).order();
}

const LanguageDefinition::Features &LanguageDefinition::features() const noexcept {
    return features_;
}

const Feature &LanguageDefinition::get(std::string_view name) const {
    auto it{features_.find(name)};
    if (it == features_.end()) {
        throw std::out_of_range("Unknown feature " + std::string(name));
    }
    return it->second;
}

LanguageBuilder &LanguageBuilder::add(Feature feature) {
    freeze(feature);
    auto id{feature.definition->name()};
    if (!features_.emplace(id, std::move(feature)).second) {
        throw std::invalid_argument("Duplicate feature " + id);
    }
    return *this;
}

LanguageBuilder &LanguageBuilder::remove(std::string_view name) {
    if (!features_.erase(std::string(name))) {
        throw std::out_of_range("Unknown feature " + std::string(name));
    }
    return *this;
}

LanguageDefinition LanguageBuilder::build() const {
    return LanguageDefinition{features_};
}

std::shared_ptr<const PreparedLanguage>
LanguageBuilder::materialize(VersionId version, const LanguageDefinition &definition) {
    return materialize(version, definition, {});
}

std::shared_ptr<const PreparedLanguage>
LanguageBuilder::materialize(VersionId version, const LanguageDefinition &definition, const QualifyType &qualify) {
    auto context{std::make_unique<BuildContext>()};
    auto order{DependencyGraph(definition).order()};
    std::vector<controllers::EngineFeature> descriptors{};
    descriptors.reserve(order.size());
    for (auto &id : order) {
        descriptors.push_back(*definition.get(id).definition);
    }
    context->engine().installFeatures(descriptors);
    for (auto &id : order) {
        const auto &feature{definition.get(id)};
        if (feature.install) {
            feature.install(*context, *feature.definition);
        }
    }
    const QualifyType root{[](std::string_view name) { return "V0::" + std::string(name); }};
    for (auto &id : order) {
        const auto &feature{definition.get(id)};
        if (feature.bind) {
            feature.bind(*context, *feature.definition, qualify ? qualify : root);
        }
    }
    context->types().finalize();
    context->engine().validateSyntax();
    return std::make_shared<const PreparedLanguage>(version, std::move(context));
}

PreparedLanguage::PreparedLanguage(VersionId version, std::unique_ptr<BuildContext> rules)
    : version_{version}, rules_{std::move(rules)} {
    if (!rules_) {
        throw std::invalid_argument("Null rule set");
    }
}

VersionId PreparedLanguage::version() const noexcept {
    return version_;
}

const BuildContext &PreparedLanguage::rules() const noexcept {
    return *rules_;
}

} // namespace qilarium::language
