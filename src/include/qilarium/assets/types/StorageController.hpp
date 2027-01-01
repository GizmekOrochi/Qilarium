/**
 * @file StorageController.hpp
 * @brief Low-level bit-addressed storage service for Qilarium types.
 *
 * Declares StorageController.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_STORAGECONTROLLER_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_STORAGECONTROLLER_HPP

#include "qilarium/assets/types/LayoutController.hpp"
#include "qilarium/assets/types/model/Capabilities.hpp"
#include "qilarium/assets/types/model/Storage.hpp"

namespace qilarium::assets::types {

/**
 * @class StorageController
 * @brief Low-level bit-addressed storage service for Qilarium types.
 *
 * StorageController materializes a type's StorageCapability when present and
 * otherwise performs direct bit-for-bit storage for the type's exact bit width. Custom capabilities receive a bounded StorageContext, so
 * their raw accesses cannot escape the current value's TypeLayout range.
 */
class StorageController final : public StorageContext {
public:
    /**
     * @brief Constructs a `StorageController` instance.
     *
     * @param types Registry providing type definitions and aliases.
     * @param layouts Layout service used for alignment and size queries.
     */
    StorageController(const TypeController &types, const LayoutController &layouts)
        : types_{types}, layouts_{layouts} {}

    StorageController(const TypeController &&, const LayoutController &) = delete;
    StorageController(const TypeController &, const LayoutController &&) = delete;

    /**
     * @brief Access the type registry backing this controller.
     */
    const TypeController &types() const noexcept override {
        return types_;
    }

    /**
     * @brief Obtain the layout used for the requested type.
     *
     * @param type Type definition or identifier used to select the representation.
     * @return Bit layout resolved for the supplied type.
     */
    TypeLayout layoutOf(const TypeId &type) const override {
        return layouts_.compute(type);
    }

    /**
     * @brief Read an exact bit interval from the backing store.
     *
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param bitSize Number of addressable bits in the requested range.
     * @return Copy of the requested bit interval.
     */
    BitValue loadBits(const BitStorage &storage, BitAddress address, std::size_t bitSize) const override;

    /**
     * @brief Stores data through `storeBits`.
     *
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    void storeBits(BitStorage &storage, BitAddress address, const BitValue &value) const override;

    /**
     * @brief Decode a value according to the requested type's storage rules.
     *
     * @param type Type definition or identifier used to select the representation.
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @return Bit representation decoded by the selected storage policy.
     */
    BitValue load(const TypeId &type, const BitStorage &storage, BitAddress address) const;

    /** Whether the type requires a capability or a change of byte order. */
    static bool requiresEncoding(const TypeDefinition &type);

    /**
     * @brief Stores data through `store`.
     *
     * @param type Type definition or identifier used to select the representation.
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    void store(const TypeId &type, BitStorage &storage, BitAddress address, const BitValue &value) const;

private:
    const TypeController &types_;
    const LayoutController &layouts_;
};

} // namespace qilarium::assets::types

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_STORAGECONTROLLER_HPP
