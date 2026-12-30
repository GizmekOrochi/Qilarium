/**
 * @file Memory.hpp
 * @brief Error categories produced by the low-level memory model.
 *
 * Declares MemoryErrorCode, MemoryError, AddressSpaceId, RegionId, AllocationId, LifetimeId.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MODEL_MEMORY_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MODEL_MEMORY_HPP

#include "qilarium/assets/memory/behavior/MemoryCapabilities.hpp"
#include "qilarium/assets/types/model/Type.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>

namespace qilarium::assets::memory {

/**
 * @enum MemoryErrorCode
 * @brief Error categories produced by the low-level memory model.
 */
enum class MemoryErrorCode {
    InvalidArgument,
    UnknownAddressSpace,
    UnknownRegion,
    UnknownAllocation,
    UnknownLifetime,
    OutOfBounds,
    InvalidAlignment,
    OutOfMemory,
    ReleasedAllocation,
    DeadLifetime,
    InvalidReference,
    DuplicateName,
    BackendMismatch,
    UnsupportedOperation
};

/**
 * @class MemoryError
 * @brief Exception carrying a stable machine-readable memory error category.
 */
class MemoryError : public std::runtime_error {
public:
    /**
     * @brief Constructs a `MemoryError` instance.
     *
     * @param code Machine-readable memory failure category.
     * @param message Human-readable explanation of the memory failure.
     */
    MemoryError(MemoryErrorCode code, std::string message);

    /**
     * @brief Report the machine-readable category of this memory error.
     */
    MemoryErrorCode code() const noexcept;

private:
    MemoryErrorCode code_{};
};

struct AddressSpaceId {
    std::size_t value{};

    /**
     * @brief Check that the identifier is distinct from its invalid sentinel.
     */
    bool valid() const noexcept;

    /**
     * @brief Implements the `operator bool` operation.
     */
    explicit operator bool() const noexcept;
    friend bool operator==(const AddressSpaceId &, const AddressSpaceId &) = default;
};

struct RegionId {
    std::size_t value{};

    /**
     * @brief Check that the identifier is distinct from its invalid sentinel.
     */
    bool valid() const noexcept;

    /**
     * @brief Implements the `operator bool` operation.
     */
    explicit operator bool() const noexcept;
    friend bool operator==(const RegionId &, const RegionId &) = default;
};

struct AllocationId {
    std::size_t value{};

    /**
     * @brief Check that the identifier is distinct from its invalid sentinel.
     */
    bool valid() const noexcept;

    /**
     * @brief Implements the `operator bool` operation.
     */
    explicit operator bool() const noexcept;
    friend bool operator==(const AllocationId &, const AllocationId &) = default;
};

struct LifetimeId {
    std::size_t value{};

    /**
     * @brief Check that the identifier is distinct from its invalid sentinel.
     */
    bool valid() const noexcept;

    /**
     * @brief Implements the `operator bool` operation.
     */
    explicit operator bool() const noexcept;
    friend bool operator==(const LifetimeId &, const LifetimeId &) = default;
};

struct AddressSpaceIdHash {
    /**
     * @brief Invokes the callable object.
     *
     * @param id Identifier of the record to look up.
     * @return Hash of the supplied key.
     */
    std::size_t operator()(AddressSpaceId id) const noexcept;
};

struct RegionIdHash {
    /**
     * @brief Invokes the callable object.
     *
     * @param id Identifier of the record to look up.
     * @return Hash of the supplied key.
     */
    std::size_t operator()(RegionId id) const noexcept;
};

struct AllocationIdHash {
    /**
     * @brief Invokes the callable object.
     *
     * @param id Identifier of the record to look up.
     * @return Hash of the supplied key.
     */
    std::size_t operator()(AllocationId id) const noexcept;
};

struct LifetimeIdHash {
    /**
     * @brief Invokes the callable object.
     *
     * @param id Identifier of the record to look up.
     * @return Hash of the supplied key.
     */
    std::size_t operator()(LifetimeId id) const noexcept;
};

/**
 * @struct Address
 * @brief Bit-precise address within one Qilarium address space.
 */
struct Address {
    AddressSpaceId space{};
    std::size_t bitOffset{};

    /**
     * @brief Advance this address by the given number of bits.
     *
     * @param bits Number of bit positions.
     */
    Address advanced(std::size_t bits) const;
    friend bool operator==(const Address &, const Address &) = default;
};

/**
 * @struct AddressRange
 * @brief Continuous bit range constrained to one address space.
 */
struct AddressRange {
    Address begin{};
    std::size_t bitSize{};

    /**
     * @brief Test whether the collection or range has zero length.
     *
     * @return True if the size is zero.
     */
    bool empty() const noexcept;

    /**
     * @brief Compute the exclusive end of the bit range.
     */
    std::size_t endBitOffset() const;

    /**
     * @brief Check whether the address or range lies entirely inside this range.
     *
     * @param address Starting address, expressed in bits.
     */
    bool contains(Address address) const;

    /**
     * @brief Check whether the address or range lies entirely inside this range.
     *
     * @param other Second range used in the containment or overlap test.
     */
    bool contains(const AddressRange &other) const;

    /**
     * @brief Test two ranges for a shared interval in the same address space.
     *
     * @param other Second range used in the containment or overlap test.
     */
    bool overlaps(const AddressRange &other) const;
};

/**
 * @struct AddressSpaceDefinition
 * @brief Immutable description of one addressable memory space.
 */
struct AddressSpaceDefinition {
    AddressSpaceId id{};
    std::string name{};
    std::size_t bitSize{};
    types::ExtensionSet extensions{};
    MemoryCapabilitySet capabilities{};
};

/**
 * @struct MemoryRegion
 * @brief Named view over a bit range. Regions do not own storage or impose hierarchy.
 */
struct MemoryRegion {
    RegionId id{};
    std::string name{};
    AddressRange range{};
    types::ExtensionSet extensions{};
    MemoryCapabilitySet capabilities{};
};

enum class AllocationState { Active, Released };

/**
 * @struct Allocation
 * @brief Reserved raw bit range. Allocations intentionally carry no TypeId.
 */
struct Allocation {
    AllocationId id{};
    RegionId region{};
    AddressRange range{};
    std::size_t alignmentBits{1};
    std::optional<LifetimeId> lifetime{};
    AllocationState state{AllocationState::Active};
    types::ExtensionSet extensions{};
    MemoryCapabilitySet capabilities{};

    /**
     * @brief Test whether this reservation is still in effect.
     */
    bool active() const noexcept;
};

struct Lifetime {
    LifetimeId id{};
    bool alive{true};
    types::ExtensionSet extensions{};
};

struct MemoryReference {
    Address address{};
    types::TypeId type{};
    std::optional<AllocationId> provenance{};
};

/**
 * @brief Target scope used by generic memory-operation dispatch.
 */
using MemoryTarget = std::variant<AddressSpaceId, RegionId, AllocationId>;

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_MODEL_MEMORY_HPP
