/**
 * @file BitValues.cpp
 * @brief Bit-backed values share their allocation with their addressable members.
 */
#include <internal/qilarium/language/interpretation/Execution.hpp>

#include <bit>
#include <cmath>

namespace qilarium::language::detail {
using namespace assets::types;

std::string bitString(const BitValue &bits) {
    std::string pattern(bits.bitSize(), '0');
    for (std::size_t n{}; n < pattern.size(); ++n) {
        if (bits.bit(n)) {
            pattern[pattern.size() - 1 - n] = '1';
        }
    }
    return pattern;
}

BitValue Datum::physical() const {
    if (!storage) {
        throw std::invalid_argument("Type has no bit storage: " + type.name);
    }
    return storage->loadBits(address, scalar.bits);
}

void Datum::attach(std::shared_ptr<BitStorage> block, BitAddress start) {
    // Rebase the whole tree when copying a packed value or nesting one inside another.
    for (auto &[key, cell] : fields) {
        cell = std::make_shared<Cell>(cell->value);
        const auto relative{cell->value.address.bitOffset - address.bitOffset};
        cell->value.attach(block, start.advanced(relative));
    }
    storage = std::move(block);
    address = start;
}

Raw Datum::transport() const {
    if (!storage) {
        return managed;
    }
    auto bits{scalar.customStorage
                  ? scalar.customStorage->rules().storage().load(TypeId{type.definition}, *storage, address)
                  : physical()};
    if (scalar.format == ScalarFormat::Opaque) {
        return Raw::string(bitString(bits));
    }
    auto width{bits.bitSize()};
    if (scalar.format == ScalarFormat::Boolean) {
        for (std::size_t i{1}; i < width; ++i) {
            if (bits.bit(i)) {
                throw std::invalid_argument("Noncanonical boolean bit pattern");
            }
        }
        return Raw::boolean(bits.bit(0));
    }
    auto word{width > 64 ? bits.extract(0, 64).toUnsigned() : bits.toUnsigned()};
    if (scalar.format == ScalarFormat::Floating) {
        auto number{width == 32 ? static_cast<double>(std::bit_cast<float>(static_cast<std::uint32_t>(word)))
                                : std::bit_cast<double>(word)};
        if (!std::isfinite(number)) {
            throw std::overflow_error("Non-finite floating bit pattern");
        }
        return Raw::floating(number);
    }
    if (scalar.encoding == IntegerEncoding::SignMagnitude || scalar.encoding == IntegerEncoding::OnesComplement) {
        if (width > 64) {
            throw std::invalid_argument("Signed encoding supports at most 64 bits");
        }
        const auto sign{std::uint64_t{1} << (width - 1)};
        if (word & sign) {
            const auto magnitude{(scalar.encoding == IntegerEncoding::SignMagnitude ? word : ~word) & (sign - 1)};
            return Raw::integer64(-static_cast<std::int64_t>(magnitude));
        }
    }
    if (scalar.format != ScalarFormat::Unsigned && width < 64 && bits.bit(width - 1)) {
        word |= ~std::uint64_t{0} << width;
    }
    for (std::size_t n{64}; n < width; ++n) {
        if (bits.bit(n) != bits.bit(63)) {
            throw std::overflow_error("Integer overflow for " + qualified(type));
        }
    }
    const auto number{std::bit_cast<std::int64_t>(word)};
    if (scalar.format == ScalarFormat::Fixed) {
        return Raw::floating(std::ldexp(static_cast<double>(number), -static_cast<int>(scalar.fractionalBits)));
    }
    return Raw::integer64(number);
}

void Datum::validateBits() const {
    if (fields.empty() && scalar.numeric()) {
        transport();
    }
    for (auto &[name, cell] : fields) {
        cell->value.validateBits();
    }
}

void Datum::replaceBits(const BitValue &bits) {
    if (!storage || bits.bitSize() != scalar.bits) {
        throw std::invalid_argument("Bit pattern width does not match " + type.name);
    }
    storage->storeBits(address, bits);
    validateBits();
}

Datum Execution::fromBits(const Type &target, const std::string &pattern) {
    if (!scalar(target).bits || scalar(target).bits != pattern.size()) {
        throw std::invalid_argument("Bit pattern width does not match " + target.name);
    }
    BitValue bits{pattern.size()};
    for (std::size_t n{}; n < pattern.size(); ++n) {
        if (pattern[n] != '0' && pattern[n] != '1') {
            throw std::invalid_argument("Expected a binary bit pattern");
        }
        bits.setBit(pattern.size() - 1 - n, pattern[n] == '1');
    }
    auto result{initialize(target, {})};
    result.replaceBits(bits);
    return result;
}

} // namespace qilarium::language::detail
