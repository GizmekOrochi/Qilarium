/// @file Feature.hpp
/// @brief Describes a language contribution using the existing engine feature identity.
#pragma once

#include <qilarium/engine/EngineController.hpp>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace qilarium::language {

/// Describes a language contribution using the existing engine feature identity.
class BuildContext;
using FeatureId = std::string;

struct Feature {
    std::shared_ptr<const controllers::EngineFeature> definition{};
    std::vector<FeatureId> dependencies{};
    std::function<void(BuildContext &, const controllers::EngineFeature &)> install{};
};

} // namespace qilarium::language
