/**
 * @file MemoryController.hpp
 * @brief Bit-precise, policy-light, behavior-extensible memory orchestration.
 *
 * Declares MemoryController.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTROLLER_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTROLLER_HPP

#include "qilarium/assets/memory/MemoryContext.hpp"
#include "qilarium/assets/memory/access/BitAccess.hpp"
#include "qilarium/assets/memory/allocation/AllocationStrategy.hpp"
#include "qilarium/assets/memory/behavior/MemoryOperations.hpp"
#include "qilarium/assets/types/LayoutController.hpp"
#include "qilarium/assets/types/StorageController.hpp"
#include "qilarium/assets/types/TypeController.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

namespace qilarium::assets::memory {

/**
 * @class MemoryController
 * @brief Bit-precise, policy-light, behavior-extensible memory orchestration.
 */
class MemoryController final {
public:
    /**
     * @brief Constructs a `MemoryController` instance.
     *
     * @param types Registry providing type definitions and aliases.
     * @param layouts Layout service used for alignment and size queries.
     * @param storage Storage controller used for typed access.
     */
    MemoryController(
        const types::TypeController &types,
        const types::LayoutController &layouts,
        const types::StorageController &storage);
    MemoryController(
        const types::TypeController &&, const types::LayoutController &, const types::StorageController &) = delete;
    MemoryController(
        const types::TypeController &, const types::LayoutController &&, const types::StorageController &) = delete;
    MemoryController(
        const types::TypeController &, const types::LayoutController &, const types::StorageController &&) = delete;

    //Global behavior

    MemoryCapabilitySet &capabilities() noexcept;

    /**
     * @brief Inspect behavior interfaces available to the memory controller.
     */
    const MemoryCapabilitySet &capabilities() const noexcept;

    /**
     * @brief Invokes an operation against one memory scope.
     *
     * Resolution order is Allocation -> Region -> AddressSpace -> global.
     * Region targets use Region -> AddressSpace -> global; AddressSpace targets
     * use AddressSpace -> global. Operation types and handlers may be defined by
     * clients without modifying Qilarium core.
     */
    template <typename Operation>
    typename Operation::Result invoke(MemoryTarget target, const typename Operation::Request &request) {
        auto *handler{resolveHandler<Operation>(target)};
        if (!handler) {
            throw MemoryError{
                MemoryErrorCode::UnsupportedOperation,
                std::string{"MemoryController::invoke: no handler for operation "} + typeid(Operation).name()};
        }
        MemoryContext context{*this};
        return handler->execute(context, request);
    }

    /**
     * @brief Dispatch a typed operation to a handler resolved for the target.
     *
     * @param target Destination of the requested operation or mapping.
     * @param request Arguments specific to the requested operation.
     */
    template <typename Operation>
    typename Operation::Result invoke(MemoryTarget target, const typename Operation::Request &request) const {
        const auto *handler{resolveHandler<Operation>(target)};
        if (!handler) {
            throw MemoryError{
                MemoryErrorCode::UnsupportedOperation,
                std::string{"MemoryController::invoke: no handler for operation "} + typeid(Operation).name()};
        }
        MemoryContext context{*this};
        return handler->execute(context, request);
    }

    //Address spaces

    AddressSpaceId registerAddressSpace(AddressSpaceDefinition definition, std::unique_ptr<BitAccess> access);

    /**
     * @brief Create an address space with a backend of matching bit capacity.
     *
     * @param name Name used to identify the entry.
     * @param bitSize Number of addressable bits in the requested range.
     * @param access Backend providing raw bit access for this address space.
     * @param extensions Additional metadata retained with the new definition.
     * @param capabilities Behavior interfaces attached to this definition.
     */
    AddressSpaceId createAddressSpace(
        std::string name,
        std::size_t bitSize,
        std::unique_ptr<BitAccess> access,
        types::ExtensionSet extensions = {},
        MemoryCapabilitySet capabilities = {});

    /**
     * @brief Check whether this address space has been registered.
     *
     * @param id Identifier of the record to look up.
     */
    bool hasAddressSpace(AddressSpaceId id) const noexcept;

    /**
     * @brief Look up an address space without requiring that it exist.
     *
     * @param id Identifier of the record to look up.
     */
    const AddressSpaceDefinition *findAddressSpace(AddressSpaceId id) const noexcept;

    /**
     * @brief Resolve an address space or report an invalid identifier.
     *
     * @param id Identifier of the record to look up.
     */
    const AddressSpaceDefinition &requireAddressSpace(AddressSpaceId id) const;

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

    //Regions

    RegionId createRegion(
        std::string name,
        AddressRange range,
        types::ExtensionSet extensions = {},
        MemoryCapabilitySet capabilities = {});

    /**
     * @brief Replace the policy that chooses new placements for the region.
     *
     * @param region Region that constrains the requested placement.
     * @param strategy Owned policy used to propose future placements in the region.
     */
    void setAllocationStrategy(RegionId region, std::unique_ptr<AllocationStrategy> strategy);

    /**
     * @brief Test whether the region ID identifies a known subrange.
     *
     * @param id Identifier of the record to look up.
     */
    bool hasRegion(RegionId id) const noexcept;

    /**
     * @brief Look up a region without requiring that it exist.
     *
     * @param id Identifier of the record to look up.
     */
    const MemoryRegion *findRegion(RegionId id) const noexcept;

    /**
     * @brief Resolve the requested region or report an unknown ID.
     *
     * @param id Identifier of the record to look up.
     */
    const MemoryRegion &requireRegion(RegionId id) const;

    //Allocations

    Allocation allocateBits(
        RegionId region,
        std::size_t bitSize,
        std::size_t alignmentBits = 1,
        std::optional<LifetimeId> lifetime = std::nullopt,
        types::ExtensionSet extensions = {},
        MemoryCapabilitySet capabilities = {});

    /**
     * @brief Reserve storage using the type layout and the region placement policy.
     *
     * @param region Region that constrains the requested placement.
     * @param type Type definition or identifier used to select the representation.
     * @param lifetime Optional lifetime associated with the managed reference.
     * @param extensions Additional metadata retained with the new definition.
     * @param capabilities Behavior interfaces attached to this definition.
     * @return A typed reference to the reserved bits.
     */
    MemoryReference allocate(
        RegionId region,
        types::TypeId type,
        std::optional<LifetimeId> lifetime = std::nullopt,
        types::ExtensionSet extensions = {},
        MemoryCapabilitySet capabilities = {});

    /**
     * @brief Releases or removes data through `release`.
     *
     * @param id Identifier of the record to look up.
     */
    void release(AllocationId id);

    /**
     * @brief Look up an allocation record by identity.
     *
     * @param id Identifier of the record to look up.
     */
    const Allocation *findAllocation(AllocationId id) const noexcept;

    /**
     * @brief Obtain an existing allocation record or report an unknown ID.
     *
     * @param id Identifier of the record to look up.
     */
    const Allocation &requireAllocation(AllocationId id) const;

    /**
     * @brief Check whether a reservation is still active.
     *
     * @param id Identifier of the record to look up.
     */
    bool allocationActive(AllocationId id) const;

    //Lifetimes

    LifetimeId beginLifetime(types::ExtensionSet extensions = {});

    /**
     * @brief Completes the operation represented by `endLifetime`.
     *
     * @param id Identifier of the record to look up.
     */
    void endLifetime(LifetimeId id);

    /**
     * @brief Check whether the lifetime is still open.
     *
     * @param id Identifier of the record to look up.
     */
    bool lifetimeAlive(LifetimeId id) const;

    /**
     * @brief Look up a lifetime record by identity.
     *
     * @param id Identifier of the record to look up.
     */
    const Lifetime *findLifetime(LifetimeId id) const noexcept;

    /**
     * @brief Obtain an existing lifetime record or report an unknown ID.
     *
     * @param id Identifier of the record to look up.
     */
    const Lifetime &requireLifetime(LifetimeId id) const;

    //References

    MemoryReference
    reference(Address address, types::TypeId type, std::optional<AllocationId> provenance = std::nullopt) const;

    /**
     * @brief Validate the reference and determine its exact covered bit range.
     *
     * @param reference Typed address and optional allocation or lifetime information.
     * @return Validated interval occupied by the referenced object.
     */
    AddressRange dereference(const MemoryReference &reference) const;

    /**
     * @brief Validates data through `validateReference`.
     *
     * @param reference Typed address and optional allocation or lifetime information.
     */
    void validateReference(const MemoryReference &reference) const;

    //Raw bit access

    types::BitValue loadBits(Address address, std::size_t bitSize) const;

    /**
     * @brief Stores data through `storeBits`.
     *
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    void storeBits(Address address, const types::BitValue &value);

    //Typed access

    types::BitValue load(const MemoryReference &reference) const;

    /**
     * @brief Stores data through `store`.
     *
     * @param reference Typed address and optional allocation or lifetime information.
     * @param value Value to store or convert.
     */
    void store(const MemoryReference &reference, const types::BitValue &value);

private:
    friend class MemoryContext;

    struct AddressSpaceRecord {
        AddressSpaceDefinition definition{};
        std::unique_ptr<BitAccess> access{};
    };

    /**
     * @brief Select a typed operation handler using the target's capabilities.
     *
     * @param target Destination of the requested operation or mapping.
     */
    template <typename Operation>
    MemoryOperationHandler<Operation> *resolveHandler(MemoryTarget target) {
        using Handler = MemoryOperationHandler<Operation>;
        if (const auto *allocationId{std::get_if<AllocationId>(&target)}) {
            Allocation &allocation{requireAllocationMutable(*allocationId)};
            if (!allocation.active()) {
                throw MemoryError{
                    MemoryErrorCode::ReleasedAllocation,
                    "MemoryController::invoke: target allocation has been released"};
            }
            if (auto *handler{allocation.capabilities.template get<Handler>()}) {
                return handler;
            }
            MemoryRegion &region{requireRegionMutable(allocation.region)};
            if (auto *handler{region.capabilities.template get<Handler>()}) {
                return handler;
            }
            AddressSpaceRecord &space{requireAddressSpaceRecord(region.range.begin.space)};
            if (auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        } else if (const auto *regionId{std::get_if<RegionId>(&target)}) {
            MemoryRegion &region{requireRegionMutable(*regionId)};
            if (auto *handler{region.capabilities.template get<Handler>()}) {
                return handler;
            }
            AddressSpaceRecord &space{requireAddressSpaceRecord(region.range.begin.space)};
            if (auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        } else if (const auto *spaceId{std::get_if<AddressSpaceId>(&target)}) {
            AddressSpaceRecord &space{requireAddressSpaceRecord(*spaceId)};
            if (auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        }
        return globalCapabilities_.template get<Handler>();
    }

    /**
     * @brief Select a typed operation handler using the target's capabilities.
     *
     * @param target Destination of the requested operation or mapping.
     */
    template <typename Operation>
    const MemoryOperationHandler<Operation> *resolveHandler(MemoryTarget target) const {
        using Handler = MemoryOperationHandler<Operation>;
        if (const auto *allocationId{std::get_if<AllocationId>(&target)}) {
            const Allocation &allocation{requireAllocation(*allocationId)};
            if (!allocation.active()) {
                throw MemoryError{
                    MemoryErrorCode::ReleasedAllocation,
                    "MemoryController::invoke: target allocation has been released"};
            }
            if (const auto *handler{allocation.capabilities.template get<Handler>()}) {
                return handler;
            }
            const MemoryRegion &region{requireRegion(allocation.region)};
            if (const auto *handler{region.capabilities.template get<Handler>()}) {
                return handler;
            }
            const AddressSpaceRecord &space{requireAddressSpaceRecord(region.range.begin.space)};
            if (const auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        } else if (const auto *regionId{std::get_if<RegionId>(&target)}) {
            const MemoryRegion &region{requireRegion(*regionId)};
            if (const auto *handler{region.capabilities.template get<Handler>()}) {
                return handler;
            }
            const AddressSpaceRecord &space{requireAddressSpaceRecord(region.range.begin.space)};
            if (const auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        } else if (const auto *spaceId{std::get_if<AddressSpaceId>(&target)}) {
            const AddressSpaceRecord &space{requireAddressSpaceRecord(*spaceId)};
            if (const auto *handler{space.definition.capabilities.template get<Handler>()}) {
                return handler;
            }
        }
        return globalCapabilities_.template get<Handler>();
    }

    /**
     * @brief Add two sizes after checking the result for overflow.
     *
     * @param left Left operand of the checked sum.
     * @param right Right operand of the checked sum.
     * @param owner Owner used to identify the origin of a diagnostic.
     */
    static std::size_t checkedAdd(std::size_t left, std::size_t right, const char *owner);

    /**
     * @brief Validates data through `validateAlignment`.
     *
     * @param alignmentBits Required alignment measured in bits.
     * @param owner Owner used to identify the origin of a diagnostic.
     */
    static void validateAlignment(std::size_t alignmentBits, const char *owner);

    /**
     * @brief Test whether a bit offset satisfies the required alignment.
     *
     * @param bitOffset Offset in bits relative to the start of the value.
     * @param alignmentBits Required alignment measured in bits.
     */
    static bool aligned(std::size_t bitOffset, std::size_t alignmentBits) noexcept;

    /**
     * @brief Select the appropriate dispatch target for a memory reference.
     *
     * @param reference Typed address and optional allocation or lifetime information.
     */
    static MemoryTarget targetFor(const MemoryReference &reference) noexcept;

    /**
     * @brief Find the internal record containing the definition and bit backend.
     *
     * @param id Identifier of the record to look up.
     */
    AddressSpaceRecord &requireAddressSpaceRecord(AddressSpaceId id);

    /**
     * @brief Find the internal record containing the definition and bit backend.
     *
     * @param id Identifier of the record to look up.
     */
    const AddressSpaceRecord &requireAddressSpaceRecord(AddressSpaceId id) const;

    /**
     * @brief Retrieve the region record for an in-place update.
     *
     * @param id Identifier of the record to look up.
     */
    MemoryRegion &requireRegionMutable(RegionId id);

    /**
     * @brief Retrieve the allocation record for an in-place update.
     *
     * @param id Identifier of the record to look up.
     */
    Allocation &requireAllocationMutable(AllocationId id);

    /**
     * @brief Validates data through `validateAddressRange`.
     *
     * @param range Contiguous interval in one address space.
     * @param owner Owner used to identify the origin of a diagnostic.
     */
    void validateAddressRange(const AddressRange &range, const char *owner) const;

    /**
     * @brief Collect reservations relevant to placement in the specified range.
     *
     * @param range Contiguous interval in one address space.
     */
    std::vector<Allocation> activeAllocationsIn(const AddressRange &range) const;

    /**
     * @brief Issue a fresh allocation identifier.
     */
    AllocationId nextAllocationId();

    /**
     * @brief Issue a fresh address space identifier.
     */
    AddressSpaceId nextAddressSpaceId();

    /**
     * @brief Issue a fresh region identifier.
     */
    RegionId nextRegionId();

    /**
     * @brief Issue a fresh lifetime identifier.
     */
    LifetimeId nextLifetimeId();

    const types::TypeController *types_{};
    const types::LayoutController *layouts_{};
    const types::StorageController *storage_{};

    MemoryCapabilitySet globalCapabilities_{};
    std::unordered_map<AddressSpaceId, AddressSpaceRecord, AddressSpaceIdHash> addressSpaces_{};
    std::unordered_map<std::string, AddressSpaceId> addressSpaceNames_{};
    std::unordered_map<RegionId, MemoryRegion, RegionIdHash> regions_{};
    std::unordered_map<RegionId, std::unique_ptr<AllocationStrategy>, RegionIdHash> allocationStrategies_{};
    std::unordered_map<AllocationId, Allocation, AllocationIdHash> allocations_{};
    std::unordered_map<LifetimeId, Lifetime, LifetimeIdHash> lifetimes_{};

    std::size_t nextAddressSpaceValue_{1};
    std::size_t nextRegionValue_{1};
    std::size_t nextAllocationValue_{1};
    std::size_t nextLifetimeValue_{1};
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MEMORYCONTROLLER_HPP
