/**
 * @file PrimitiveFeature.hpp
 * @brief Shared primitive contribution used by host code and language reflection.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_PRIMITIVEFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_PRIMITIVEFEATURE_HPP

#include "../../definition/Feature.hpp"
#include <qilarium/assets/types/model/Type.hpp>
#include <cstddef>
#include <string>
#include <vector>

namespace qilarium::language::features {

/** Runtime scalar formats, independent of source-level type names. */
enum class ScalarFormat { Opaque, Signed, Unsigned, Floating, Boolean, Character, Text, Fixed };

/** Immutable runtime metadata attached to primitive descriptors. */
struct ScalarSemantics {
    ScalarFormat format{ScalarFormat::Opaque};
    std::size_t fractionalBits{};
};

/**
 * Define an independent primitive using the same feature installed by QLM.
 * Supports signed, unsigned, ones-complement, sign-magnitude, float, bool, char, text, opaque and fixed.
 * Numeric byte order can be native, little or big.
 */
Feature primitiveFeature(std::string name, std::size_t bits, std::size_t alignmentBits, std::string format,
                         std::size_t fractionalBits = 0, std::string byteOrder = "native");

/** Select the default integer, real, truth, character or text type. */
Feature scalarRoleFeature(std::string role, std::string type);

/** Fixed-width packed primitive with named, homogeneous scalar components. */
Feature packedPrimitiveFeature(std::string name, std::string component, std::vector<std::string> members);

/** An explicit bit offset and a nominal field type in a primitive layout. */
struct BitField {
    std::string name{}, type{};
    std::size_t offset{};
};

Feature layoutPrimitiveFeature(std::string name, std::size_t bits, std::size_t alignment,
                               std::vector<BitField> fields);

/** Handler names shared by QLM and native function registries. */
struct Handler {
    std::string name{};
    bool inferResult{};
};

/** Byte-independent physical encoding via two named functions. */
struct Codec {
    std::string source{}, encode{}, decode{};
};

Feature codecPrimitiveFeature(std::string name, std::size_t bits, std::size_t alignment, Codec codec);

/** Bare operands follow the current revision. Qualified operands pin a specific revision. */
Feature operatorFeature(std::string token, std::vector<std::string> operands, std::string result, std::string handler);

Feature conversionFeature(std::string source, std::string target, std::string handler = {},
                          assets::types::ConversionKind kind = assets::types::ConversionKind::Implicit,
                          std::size_t rank = 1);

/** Bind a literal suffix to a type through a revisioned feature. */
Feature literalSuffixFeature(std::string suffix, std::string type, std::string literalKind);

} // namespace qilarium::language::features

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_FEATURES_TYPES_PRIMITIVEFEATURE_HPP
