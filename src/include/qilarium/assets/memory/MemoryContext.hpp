/**
 * @file MemoryContext.hpp
 * @brief Controlled façade exposed to memory operation handlers.
 *
 * Declares MemoryContext.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTEXT_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTEXT_HPP

#include "qilarium/assets/memory/model/Memory.hpp"

namespace qilarium::assets::types {

class TypeController;
class LayoutController;
class StorageController;

} // namespace qilarium::assets::types

namespace qilarium::assets::memory {

class BitAccess;
class MemoryController;

/**
 * @class MemoryContext
 * @brief Controlled façade exposed to memory operation handlers.
 */
class MemoryContext final {
public:
    /**
     * @brief Access the type registry backing this controller.
     */
    const types::TypeController &types() const noexcept;

    /**
     * @brief Access the layout controller used to compute sizes and alignment.
     */
    const types::LayoutController &layouts() const noexcept;

    /**
     * @brief Access the service that encodes and decodes typed values.
     */
    const types::StorageController &storage() const noexcept;

    /**
     * @brief Returns the requested address-space definition.
     *
     * @param id Identifier of the record to look up.
     */
    const AddressSpaceDefinition &addressSpace(AddressSpaceId id) const;

    /**
     * @brief Inspect the selected named range in an address space.
     *
     * @param id Identifier of the record to look up.
     */
    const MemoryRegion &region(RegionId id) const;

    /**
     * @brief Find a reservation by its allocation ID.
     *
     * @param id Identifier of the record to look up.
     */
    const Allocation &allocation(AllocationId id) const;

    /**
     * @brief Access the backing bit store for an address space.
     *
     * @param id Identifier of the record to look up.
     */
    const BitAccess &access(AddressSpaceId id) const;

    /**
     * @brief Access the backing bit store for an address space.
     *
     * @param id Identifier of the record to look up.
     */
    BitAccess &access(AddressSpaceId id);

private:
    friend class MemoryController;

    /**
     * @brief Constructs a `MemoryContext` instance.
     *
     * @param controller Memory controller that owns the exposed resources.
     */
    explicit MemoryContext(MemoryController &controller) noexcept;

    /**
     * @brief Constructs a `MemoryContext` instance.
     *
     * @param controller Memory controller that owns the exposed resources.
     */
    explicit MemoryContext(const MemoryController &controller) noexcept;

    const MemoryController *controller_{};
    MemoryController *mutableController_{};
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTEXT_HPP
