/**
 * @file MemoryCapabilities.hpp
 * @brief Base class for behavior attached to memory scopes.
 *
 * Declares MemoryCapability, MemoryCapabilitySet, MemoryOperationHandler.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYCAPABILITIES_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYCAPABILITIES_HPP

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace qilarium::assets::memory {

class MemoryContext;

/**
 * @class MemoryCapability
 * @brief Base class for behavior attached to memory scopes.
 */
class MemoryCapability {
public:
    /**
     * @brief Destroys the `MemoryCapability` instance.
     */
    virtual ~MemoryCapability() = default;
};

/**
 * @class MemoryCapabilitySet
 * @brief Type-indexed behavior registry for memory scopes.
 *
 * Capabilities are indexed by their public interface type. Exactly one active
 * implementation exists per interface in a given scope. Freezing prevents the
 * capability topology from changing; capability implementations may still keep
 * their own mutable runtime state.
 */
class MemoryCapabilitySet final {
public:
    /**
     * @brief Constructs a `MemoryCapabilitySet` instance.
     */
    MemoryCapabilitySet() = default;

    /**
     * @brief Construct a typed entry directly in the collection.
     *
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return Reference to the object constructed in the collection.
     */
    template <typename Capability, typename Implementation = Capability, typename... Args>
    const Implementation &emplace(Args &&...args) {
        static_assert(std::is_base_of_v<MemoryCapability, Capability>, "Capability must derive from MemoryCapability");
        static_assert(std::is_base_of_v<Capability, Implementation>, "Implementation must derive from Capability");
        ensureMutable();
        auto value{std::make_shared<Implementation>(std::forward<Args>(args)...)};
        const Implementation &reference{*value};
        values_.insert_or_assign(std::type_index(typeid(Capability)), std::move(value));
        return reference;
    }

    /**
     * @brief Test for a registered entry without retrieving it.
     *
     * @return True if the requested entry is present.
     */
    template <typename Capability>
    bool has() const noexcept {
        static_assert(std::is_base_of_v<MemoryCapability, Capability>, "Capability must derive from MemoryCapability");
        return values_.find(std::type_index(typeid(Capability))) != values_.end();
    }

    /**
     * @brief Look up the requested type without throwing for a missing entry.
     *
     * @return Pointer to the matching entry, or @c nullptr if lookup fails.
     */
    template <typename Capability>
    Capability *get() noexcept {
        static_assert(std::is_base_of_v<MemoryCapability, Capability>, "Capability must derive from MemoryCapability");
        const auto it{values_.find(std::type_index(typeid(Capability)))};
        return it == values_.end() ? nullptr : static_cast<Capability *>(it->second.get());
    }

    /**
     * @brief Look up the requested type without throwing for a missing entry.
     *
     * @return Pointer to the matching entry, or @c nullptr if lookup fails.
     */
    template <typename Capability>
    const Capability *get() const noexcept {
        static_assert(std::is_base_of_v<MemoryCapability, Capability>, "Capability must derive from MemoryCapability");
        const auto it{values_.find(std::type_index(typeid(Capability)))};
        return it == values_.end() ? nullptr : static_cast<const Capability *>(it->second.get());
    }

    /**
     * @brief Remove an entry by its metadata key.
     */
    template <typename Capability>
    void erase() {
        static_assert(std::is_base_of_v<MemoryCapability, Capability>, "Capability must derive from MemoryCapability");
        ensureMutable();
        values_.erase(std::type_index(typeid(Capability)));
    }

    /**
     * @brief Remove all entries from the mutable collection.
     */
    void clear();

    /**
     * @brief Prevent further changes to this collection.
     */
    void freeze() noexcept;

    /**
     * @brief Check whether the collection rejects further mutation.
     *
     * @return True once changes have been disabled.
     */
    bool frozen() const noexcept;

    /**
     * @brief Count the entries currently held by the collection.
     *
     * @return Number of entries.
     */
    std::size_t size() const noexcept;

    /**
     * @brief Test whether the collection or range has zero length.
     *
     * @return True if the size is zero.
     */
    bool empty() const noexcept;

private:
    /**
     * @brief Reject an attempt to modify a frozen definition.
     */
    void ensureMutable() const;

    std::unordered_map<std::type_index, std::shared_ptr<MemoryCapability>> values_{};
    bool frozen_{};
};

/**
 * @brief Typed handler interface for a memory operation unknown to Qilarium core.
 */
template <typename Operation>
class MemoryOperationHandler : public MemoryCapability {
public:
    using Request = typename Operation::Request;
    using Result = typename Operation::Result;

    /**
     * @brief Destroys the `MemoryOperationHandler<Operation>` instance.
     */
    ~MemoryOperationHandler() override = default;

    /**
     * @brief Execute the requested memory operation in the supplied context.
     *
     * @param context Active context for the operation and its nested requests.
     * @param request Arguments specific to the requested operation.
     */
    virtual Result execute(MemoryContext &context, const Request &request) const = 0;
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_BEHAVIOR_MEMORYCAPABILITIES_HPP
