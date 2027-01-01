/**
 * @file Feature.hpp
 * @brief Describes a language contribution using the existing engine feature identity.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_FEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_FEATURE_HPP

#include <qilarium/engine/EngineController.hpp>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace qilarium::language {

/**
 * @brief Context supplied to a feature installer.
 */
class BuildContext;
using FeatureId = std::string;

/** Return the qualified identity of a currently installed type. Valid during binding only. */
using QualifyType = std::function<std::string(std::string_view)>;

/**
 * @struct Feature
 * @brief One contribution to a language, with a descriptor and installation requirements.
 */
struct Feature {
    std::shared_ptr<const controllers::EngineFeature> definition{}; /**< Named descriptor copied into the published definition. */
    std::vector<FeatureId> dependencies{}; /**< Identifiers that must be installed before this feature. */
    std::function<void(BuildContext &, const controllers::EngineFeature &)> install{}; /**< Optional callback for configuring the newly created build context. */
    /** Bind signatures once every installer has registered its types and syntax. */
    std::function<void(BuildContext &, const controllers::EngineFeature &, const QualifyType &)> bind{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_DEFINITION_FEATURE_HPP
