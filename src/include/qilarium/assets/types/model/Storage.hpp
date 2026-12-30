/**
 * @file Storage.hpp
 * @brief Bit-addressed location inside a storage object.
 *
 * Declares BitAddress, BitValue, BitStorage.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_STORAGE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_STORAGE_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace qilarium::assets::types {

/**
 * @struct BitAddress
 * @brief Bit-addressed location inside a storage object.
 */
struct BitAddress {
    std::size_t bitOffset{};

    /**
     * @brief Advance this address by the given number of bits.
     *
     * @param bits Number of bit positions.
     */
    BitAddress advanced(std::size_t bits) const {
        if (bitOffset > static_cast<std::size_t>(-1) - bits) {
            throw std::runtime_error("BitAddress::advanced: address overflow");
        }
        return BitAddress{bitOffset + bits};
    }
};

/**
 * @class BitValue
 * @brief Owned bit sequence used by the low-level storage API.
 */
class BitValue final {
public:
    /**
     * @brief Constructs a `BitValue` instance.
     *
     * @param bitSize Number of addressable bits in the requested range.
     */
    explicit BitValue(std::size_t bitSize = 0);

    /**
     * @brief Encode an unsigned integer at the requested bit width.
     *
     * @param value Value to store or convert.
     * @param bitSize Number of addressable bits in the requested range.
     */
    static BitValue fromUnsigned(std::uint64_t value, std::size_t bitSize);

    /**
     * @brief Read the exact number of bits represented by this object.
     *
     * @return Number of addressable bits.
     */
    std::size_t bitSize() const noexcept {
        return bitSize_;
    }

    /**
     * @brief Count the bytes needed to hold all bits, including a partial final byte.
     *
     * @return Number of whole backing bytes.
     */
    std::size_t byteSize() const noexcept {
        return bytes_.size();
    }

    /**
     * @brief Test whether the collection or range has zero length.
     *
     * @return True if the size is zero.
     */
    bool empty() const noexcept {
        return bitSize_ == 0;
    }

    /**
     * @brief Read a single bit by zero-based position.
     *
     * @param index Zero-based position of the bit to access.
     * @return The bit at the requested position.
     */
    bool bit(std::size_t index) const;

    /**
     * @brief Change one bit while preserving its neighbors.
     *
     * @param index Zero-based position of the bit to access.
     * @param value New state of the selected bit.
     */
    void setBit(std::size_t index, bool value);

    /**
     * @brief Decode the bit pattern as an unsigned integer.
     *
     * @return Unsigned interpretation of the stored bits.
     */
    std::uint64_t toUnsigned() const;

    /**
     * @brief Copy a contiguous interval into a new bit value.
     *
     * @param bitOffset Offset in bits relative to the start of the value.
     * @param bitSize Number of addressable bits in the requested range.
     */
    BitValue extract(std::size_t bitOffset, std::size_t bitSize) const;

    /**
     * @brief Overwrite a contiguous interval with the supplied bit value.
     *
     * @param bitOffset Offset in bits relative to the start of the value.
     * @param value Value to store or convert.
     */
    void insert(std::size_t bitOffset, const BitValue &value);

    /**
     * @brief Produce a copy shifted towards higher bit positions.
     *
     * @param count Number of positions to shift.
     */
    BitValue shiftedLeft(std::size_t count) const;

    /**
     * @brief Produce a copy shifted towards lower bit positions.
     *
     * @param count Number of positions to shift.
     */
    BitValue shiftedRight(std::size_t count) const;

    /**
     * @brief Retain only the bits selected by the mask.
     *
     * @param mask Bit pattern selecting the positions to retain.
     */
    BitValue masked(const BitValue &mask) const;

    /**
     * @brief Access the byte representation that backs the bit sequence.
     */
    std::span<const std::uint8_t> bytes() const noexcept {
        return bytes_;
    }

private:
    /**
     * @brief Clear padding above the logical width in the last byte.
     */
    void clearUnusedHighBits() noexcept;

    std::size_t bitSize_{};
    std::vector<std::uint8_t> bytes_{};
};

/**
 * @class BitStorage
 * @brief Mutable bit-addressed backing storage. Bit zero is the LSB of byte zero.
 */
class BitStorage final {
public:
    /**
     * @brief Constructs a `BitStorage` instance.
     *
     * @param bitSize Number of addressable bits in the requested range.
     */
    explicit BitStorage(std::size_t bitSize = 0);

    /**
     * @brief Read the exact number of bits represented by this object.
     *
     * @return Number of addressable bits.
     */
    std::size_t bitSize() const noexcept {
        return bitSize_;
    }

    /**
     * @brief Count the bytes needed to hold all bits, including a partial final byte.
     *
     * @return Number of whole backing bytes.
     */
    std::size_t byteSize() const noexcept {
        return bytes_.size();
    }

    /**
     * @brief Read an exact bit interval from the backing store.
     *
     * @param address Starting address, expressed in bits.
     * @param bitSize Number of addressable bits in the requested range.
     * @return Copy of the requested bit interval.
     */
    BitValue loadBits(BitAddress address, std::size_t bitSize) const;

    /**
     * @brief Stores data through `storeBits`.
     *
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    void storeBits(BitAddress address, const BitValue &value);

    /**
     * @brief Read a single bit by zero-based position.
     *
     * @param index Zero-based position of the bit to access.
     * @return The bit at the requested position.
     */
    bool bit(std::size_t index) const;

    /**
     * @brief Access the byte representation that backs the bit sequence.
     */
    std::span<const std::uint8_t> bytes() const noexcept {
        return bytes_;
    }

private:
    /**
     * @brief Validates data through `validateRange`.
     *
     * @param address Starting address, expressed in bits.
     * @param bitSize Number of addressable bits in the requested range.
     * @param owner Owner used to identify the origin of a diagnostic.
     */
    void validateRange(BitAddress address, std::size_t bitSize, const char *owner) const;

    std::size_t bitSize_{};
    std::vector<std::uint8_t> bytes_{};
};

} // namespace qilarium::assets::types

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_STORAGE_HPP
