/**
 * @file BitAccess.cpp
 * @brief Implementation of BitAccess in the access module.
 *
 * @see qilarium/assets/memory/access/BitAccess.hpp
 */

#include "qilarium/assets/memory/access/BitAccess.hpp"

namespace qilarium::assets::memory {

/**
 * @brief Constructs a `BitStorageAccess` instance.
 *
 * @param[in] bitSize Number of bits in the requested range.
 */
BitStorageAccess::BitStorageAccess(std::size_t bitSize) : storage_{bitSize} {}

/**
 * @brief Report the addressable capacity in bits.
 *
 * @return Total bit count. The first addressed bit has offset zero.
 */
std::size_t BitStorageAccess::bitSize() const noexcept {
    return storage_.bitSize();
}

/**
 * @brief Read a contiguous range in bit coordinates.
 *
 * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
 * @param[in] bitSize Number of bits in the requested range.
 * @return A BitValue containing the requested bits.
 */
types::BitValue BitStorageAccess::loadBits(std::size_t bitOffset, std::size_t bitSize) const {
    return storage_.loadBits(types::BitAddress{bitOffset}, bitSize);
}

/**
 * @brief Write a contiguous range whose length is determined by the supplied value.
 *
 * @param[in] bitOffset Offset of the first addressed bit, measured from the beginning of this backend.
 * @param[in] value Bit sequence to write beginning at bitOffset.
 */
void BitStorageAccess::storeBits(std::size_t bitOffset, const types::BitValue &value) {
    storage_.storeBits(types::BitAddress{bitOffset}, value);
}

/**
 * @brief Access the storage owned by this backend.
 *
 * @return Reference to the backing BitStorage, valid for the lifetime of this object.
 */
const types::BitStorage &BitStorageAccess::storage() const noexcept {
    return storage_;
}

/**
 * @brief Access the storage owned by this backend.
 *
 * @return Reference to the backing BitStorage, valid for the lifetime of this object.
 */
types::BitStorage &BitStorageAccess::storage() noexcept {
    return storage_;
}

} // namespace qilarium::assets::memory
