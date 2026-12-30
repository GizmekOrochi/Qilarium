/**
 * @file LanguageReflection.cpp
 * @brief Copy-on-write access to reflected EngineFeature properties.
 */
#include <qilarium/language/reflection/LanguageReflection.hpp>
#include <limits>

namespace qilarium::language {

LanguageReflection::LanguageReflection(VersionHistory &history) : history_{history} {}

std::vector<std::string> LanguageReflection::get(VersionId id, std::string_view key) const {
    return history_.resolve(id, key).definition->get();
}

std::any LanguageReflection::get(VersionId id, std::string_view key, std::string_view property) const {
    return history_.resolve(id, key).definition->get(property);
}

VersionId LanguageReflection::set(VersionId id, std::string_view key, std::string_view property, std::any value) {
    auto feature{history_.resolve(id, key)};
    auto descriptor{std::make_shared<controllers::EngineFeature>(*feature.definition)};
    auto previous{descriptor->get(property)};
    if (previous.type() == typeid(std::size_t) && value.type() == typeid(int)) {
        auto n{std::any_cast<int>(value)};
        if (n < 0) {
            throw std::invalid_argument("Negative size");
        }
        value = static_cast<std::size_t>(n);
    }
    descriptor->set(property, value);
    if ((property == "size" || property == "bits") &&
        history_.prepare(id)->rules().types().hasPrimitive(std::string(key))) {
        auto n{std::any_cast<std::size_t>(value)};
        if (!n || n > std::numeric_limits<std::size_t>::max() / 8) {
            throw std::invalid_argument("Invalid type width");
        }
        if (property == "size") {
            descriptor->set("bits", n * 8);
        } else {
            descriptor->set("size", (n + 7) / 8);
        }
    }
    feature.definition = std::move(descriptor);
    return history_.edit(id, std::string(key), std::string(property), std::move(value), std::move(feature));
}

} // namespace qilarium::language
