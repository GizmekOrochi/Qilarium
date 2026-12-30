/**
 * @file LayoutController.hpp
 * @brief Reusable layout-resolution session with recursion tracking and caching.
 *
 * Declares LayoutResolutionSession, LayoutController.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_LAYOUTCONTROLLER_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_LAYOUTCONTROLLER_HPP

#include "qilarium/assets/types/TypeController.hpp"
#include "qilarium/assets/types/model/Capabilities.hpp"

#include <unordered_map>
#include <unordered_set>

namespace qilarium::assets::types {

/**
 * @class LayoutResolutionSession
 * @brief Reusable layout-resolution session with recursion tracking and caching.
 *
 * A session keeps one cache for an entire higher-level operation. Custom
 * capabilities that recursively ask for other layouts therefore reuse the same
 * resolved descriptors instead of starting independent computations.
 */
class LayoutResolutionSession final : public LayoutContext {
public:
    /**
     * @brief Constructs a `LayoutResolutionSession` instance.
     *
     * @param types Registry providing type definitions and aliases.
     */
    explicit LayoutResolutionSession(const TypeController &types) : types_{&types} {}

    LayoutResolutionSession(const TypeController &&) = delete; // Borrow only lvalues.

    /**
     * @brief Returns the type registry used by this session.
     */
    const TypeController &types() const noexcept override {
        return *types_;
    }

    /**
     * @brief Resolves a type layout using this session's recursion guard/cache.
     * @param type Type or alias to resolve.
     * @return Resolved layout.
     */
    TypeLayout layoutOf(const TypeId &type) const override;

private:
    const TypeController *types_{};
    mutable std::unordered_set<TypeId, TypeIdHash> active_{};
    mutable std::unordered_map<TypeId, TypeLayout, TypeIdHash> cache_{};
};

/**
 * @class LayoutController
 * @brief Resolves type layouts without embedding ABI policy in TypeController.
 */
class LayoutController final {
public:
    /**
     * @brief Constructs a `LayoutController` instance.
     *
     * @param types Registry providing type definitions and aliases.
     */
    explicit LayoutController(const TypeController &types) : types_{&types} {}

    LayoutController(const TypeController &&) = delete; // Borrow only lvalues.

    /**
     * @brief Creates a reusable resolution session for one higher-level operation.
     */
    LayoutResolutionSession session() const;

    /**
     * @brief Compute bit size, alignment and component positions for the given type.
     *
     * @param type Type definition or identifier used to select the representation.
     * @return Layout expressed in bits, including the required alignment.
     */
    TypeLayout compute(const TypeId &type) const;

    /**
     * @brief Check for a primitive layout or a registered layout capability.
     *
     * @param type Type definition or identifier used to select the representation.
     */
    bool hasLayout(const TypeId &type) const;

private:
    const TypeController *types_{};
};

} // namespace qilarium::assets::types

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_LAYOUTCONTROLLER_HPP
