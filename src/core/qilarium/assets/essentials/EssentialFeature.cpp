/**
 * @file EssentialFeature.cpp
 * @brief Implementation of EssentialFeature in the essentials module.
 *
 * @see qilarium/assets/essentials/EssentialFeature.hpp
 */

#include "qilarium/assets/essentials/EssentialFeature.hpp"

#include <utility>

namespace qilarium::assets::essentials {

/**
 * @brief Destroys the `EssentialFeature` instance.
 */
EssentialFeature::~EssentialFeature() = default;

void EssentialFeature::reflect(Properties &property) const {
    property.bind<EssentialFeature>("id", [](const auto &f) { return f.info().id; });
    property.bind<EssentialFeature>("version", [](const auto &f) { return f.info().version; });
    property.bind<EssentialFeature>("description", [](const auto &f) { return f.info().description; });
    property.bind<EssentialFeature>("nodeKinds", [](const auto &f) { return f.info().nodeKinds; });
    property.bind<EssentialFeature>("traits", [](const auto &f) { return f.info().traits; });
    property.bind<EssentialFeature>("capabilities", [](const auto &f) { return f.info().capabilities; });
    property.bind<EssentialFeature>("requirements", [](const auto &f) { return f.info().requirements; });
}

/**
 * @brief Adds the supplied behavior through `merge`.
 *
 * @param pack Value supplied for `pack`.
 * @return Value produced by the operation.
 */
EssentialPack &EssentialPack::merge(EssentialPack pack) {
    for (auto &feature : pack.features) {
        features.push_back(std::move(feature));
    }

    pack.features.clear();
    return *this;
}

} // namespace qilarium::assets::essentials
