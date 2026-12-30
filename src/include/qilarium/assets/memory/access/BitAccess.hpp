/**
 * @file BitAccess.hpp
 * @brief Raw bit-access backend for an address space.
 *
 * Declares BitAccess, BitStorageAccess.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ACCESS_BITACCESS_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ACCESS_BITACCESS_HPP

#include "qilarium/assets/types/model/Storage.hpp"

#include <cstddef>

namespace qilarium::assets::memory {

/**
 * @class BitAccess
 * @brief Raw bit-access backend for an address space.
 */
class BitAccess {
public:
    /**
     * @brief Destroys the `BitAccess` instance.
     */
    virtual ~BitAccess() = default;

    /**
     * @brief Report the addressable capacity in bits.
     *
     * @return Total bit count. The first addressed bit has offset zero.
     */
    virtual std::size_t bitSize() const noexcept = 0;

    /**
     * @brief Read a contiguous range in bit coordinates.
     *
     * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
     * @param[in] bitSize Number of bits in the requested range.
     * @return A BitValue containing the requested bits.
     */
    virtual types::BitValue loadBits(std::size_t bitOffset, std::size_t bitSize) const = 0;

    /**
     * @brief Write a contiguous range whose length is determined by the supplied value.
     *
     * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
     * @param[in] value Bit sequence to write beginning at bitOffset.
     */
    virtual void storeBits(std::size_t bitOffset, const types::BitValue &value) = 0;
};

/**
 * @class BitStorageAccess
 * @brief Standard in-memory BitAccess implementation backed by types::BitStorage.
 */
class BitStorageAccess final : public BitAccess {
public:
    /**
     * @brief Constructs a `BitStorageAccess` instance.
     *
     * @param[in] bitSize Number of bits in the requested range.
     */
    explicit BitStorageAccess(std::size_t bitSize);

    /**
     * @brief Report the addressable capacity in bits.
     *
     * @return Total bit count. The first addressed bit has offset zero.
     */
    std::size_t bitSize() const noexcept override;

    /**
     * @brief Read a contiguous range in bit coordinates.
     *
     * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
     * @param[in] bitSize Number of bits in the requested range.
     * @return A BitValue containing the requested bits.
     */
    types::BitValue loadBits(std::size_t bitOffset, std::size_t bitSize) const override;

    /**
     * @brief Write a contiguous range whose length is determined by the supplied value.
     *
     * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
     * @param[in] value Bit sequence to write beginning at bitOffset.
     */
    void storeBits(std::size_t bitOffset, const types::BitValue &value) override;

    /**
     * @brief Access the storage owned by this backend.
     *
     * @return Reference to the backing BitStorage, valid for the lifetime of this object.
     */
    const types::BitStorage &storage() const noexcept;

    /**
     * @brief Access the storage owned by this backend.
     *
     * @return Reference to the backing BitStorage, valid for the lifetime of this object.
     */
    types::BitStorage &storage() noexcept;

private:
    types::BitStorage storage_{};
};

} // namespace qilarium::assets::memory

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_MEMORY_ACCESS_BITACCESS_HPP
