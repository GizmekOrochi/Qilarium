/**
 * @file Type.hpp
 * @brief Source-level name used to identify a type in the language type system.
 *
 * Declares TypeId, TypeIdHash, ExtensionSet, TypeCapability, TypeCapabilities, TypeDefinition.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_TYPE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_TYPE_HPP

#include "qilarium/engine/foundation/Reflectable.hpp"

#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace qilarium::assets::types {

/**
 * @struct TypeId
 * @brief Source-level name used to identify a type in the language type system.
 */
struct TypeId {
    std::string name{}; /**< Source-level type name. */

    /**
     * @brief Constructs an invalid/empty type identifier.
     */
    TypeId() = default;

    /**
     * @brief Constructs a type identifier from its source-level name.
     * @param value Type name.
     */
    explicit TypeId(std::string value) : name{std::move(value)} {}

    /**
     * @brief Reports whether the identifier contains a non-empty name.
     * @return true when the identifier is valid.
     */
    bool valid() const noexcept {
        return !name.empty();
    }

    /**
     * @brief Boolean shorthand for valid().
     */
    explicit operator bool() const noexcept {
        return valid();
    }

    /**
     * @brief Compares two type identifiers by name.
     */
    friend bool operator==(const TypeId &, const TypeId &) = default;
};

/**
 * @struct TypeIdHash
 * @brief Hash functor for TypeId.
 */
struct TypeIdHash {
    /**
     * @brief Computes a hash from the contained type name.
     * @param id Type identifier to hash.
     * @return Hash value suitable for unordered containers.
     */
    std::size_t operator()(const TypeId &id) const noexcept {
        return std::hash<std::string>{}(id.name);
    }
};

/**
 * @class ExtensionSet
 * @brief Type-indexed metadata storage used by the type system.
 *
 * Extensions allow language implementations to attach custom strongly typed
 * metadata without extending Qilarium's built-in descriptors. Once frozen, the
 * set rejects mutation and all stored objects remain const.
 */
class ExtensionSet final {
public:
    /**
     * @brief Constructs and stores an extension of type T.
     * @tparam T Extension type.
     * @tparam Args Constructor argument types.
     * @param args Arguments forwarded to T's constructor.
     * @return Const reference to the stored extension.
     * @throws std::runtime_error if the set has already been frozen.
     */
    template <typename T, typename... Args>
    const T &emplace(Args &&...args) {
        static_assert(!std::is_reference_v<T>, "extension type cannot be a reference");
        ensureMutable();
        auto value{std::make_shared<const T>(std::forward<Args>(args)...)};
        const T &reference{*value};
        values_.insert_or_assign(std::type_index(typeid(T)), std::move(value));
        return reference;
    }

    /**
     * @brief Stores an extension value.
     * @tparam T Extension type.
     * @param value Value to store.
     * @return Const reference to the stored extension.
     * @throws std::runtime_error if the set has already been frozen.
     */
    template <typename T>
    const T &set(T value) {
        return emplace<T>(std::move(value));
    }

    /**
     * @brief Checks whether an extension of type T is present.
     * @tparam T Extension type.
     * @return true when an extension of type T exists.
     */
    template <typename T>
    bool has() const noexcept {
        return values_.find(std::type_index(typeid(T))) != values_.end();
    }

    /**
     * @brief Retrieves an extension by its C++ type.
     * @tparam T Extension type.
     * @return Pointer to the stored extension, or nullptr when absent.
     */
    template <typename T>
    const T *get() const noexcept {
        const auto it{values_.find(std::type_index(typeid(T)))};
        return it == values_.end() ? nullptr : static_cast<const T *>(it->second.get());
    }

    /**
     * @brief Removes an extension by type.
     * @tparam T Extension type.
     * @throws std::runtime_error if the set has already been frozen.
     */
    template <typename T>
    void erase() {
        ensureMutable();
        values_.erase(std::type_index(typeid(T)));
    }

    /**
     * @brief Removes all stored extensions.
     * @throws std::runtime_error if the set has already been frozen.
     */
    void clear() {
        ensureMutable();
        values_.clear();
    }

    /**
     * @brief Prevents any further mutation of the extension set.
     */
    void freeze() noexcept {
        frozen_ = true;
    }

    /**
     * @brief Reports whether the set is immutable.
     */
    bool frozen() const noexcept {
        return frozen_;
    }

    /**
     * @brief Returns the number of stored extension types.
     */
    std::size_t size() const noexcept {
        return values_.size();
    }

    /**
     * @brief Reports whether no extensions are stored.
     */
    bool empty() const noexcept {
        return values_.empty();
    }

private:
    /**
     * @brief Reject an attempt to modify a frozen definition.
     */
    void ensureMutable() const {
        if (frozen_) {
            throw std::runtime_error("ExtensionSet: committed metadata is immutable");
        }
    }

    std::unordered_map<std::type_index, std::shared_ptr<const void>> values_{};
    bool frozen_{};
};

/**
 * @class TypeCapability
 * @brief Base class for optional behavior attached to a type descriptor.
 *
 * Capabilities complement ExtensionSet: extensions store immutable metadata,
 * while capabilities expose polymorphic behavior such as composition, layout,
 * or member lookup.
 */
class TypeCapability {
public:
    /**
     * @brief Destroys the `TypeCapability` instance.
     */
    virtual ~TypeCapability() = default;
};

/**
 * @class TypeCapabilities
 * @brief Type-indexed registry of behavior capabilities.
 *
 * Capabilities are registered by their public interface type. Exactly one
 * active implementation is stored per capability interface; registering the
 * same interface again replaces the previous behavior. Target- or ABI-specific
 * variants should therefore be selected by the capability/context rather than
 * stored as parallel entries under the same interface.
 */
class TypeCapabilities final {
public:
    /**
     * @brief Construct a typed entry directly in the collection.
     *
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return Reference to the object constructed in the collection.
     */
    template <typename Capability, typename Implementation = Capability, typename... Args>
    const Implementation &emplace(Args &&...args) {
        static_assert(std::is_base_of_v<TypeCapability, Capability>, "Capability must derive from TypeCapability");
        static_assert(std::is_base_of_v<Capability, Implementation>, "Implementation must derive from Capability");
        ensureMutable();
        auto value{std::make_shared<const Implementation>(std::forward<Args>(args)...)};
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
        static_assert(std::is_base_of_v<TypeCapability, Capability>, "Capability must derive from TypeCapability");
        return values_.find(std::type_index(typeid(Capability))) != values_.end();
    }

    /**
     * @brief Look up the requested type without throwing for a missing entry.
     *
     * @return Pointer to the matching entry, or @c nullptr if lookup fails.
     */
    template <typename Capability>
    const Capability *get() const noexcept {
        static_assert(std::is_base_of_v<TypeCapability, Capability>, "Capability must derive from TypeCapability");
        const auto it{values_.find(std::type_index(typeid(Capability)))};
        return it == values_.end() ? nullptr : static_cast<const Capability *>(it->second.get());
    }

    /**
     * @brief Remove an entry by its metadata key.
     */
    template <typename Capability>
    void erase() {
        static_assert(std::is_base_of_v<TypeCapability, Capability>, "Capability must derive from TypeCapability");
        ensureMutable();
        values_.erase(std::type_index(typeid(Capability)));
    }

    /**
     * @brief Remove all entries from the mutable collection.
     */
    void clear() {
        ensureMutable();
        values_.clear();
    }

    /**
     * @brief Prevent further changes to this collection.
     */
    void freeze() noexcept {
        frozen_ = true;
    }

    /**
     * @brief Check whether the collection rejects further mutation.
     *
     * @return True once changes have been disabled.
     */
    bool frozen() const noexcept {
        return frozen_;
    }

    /**
     * @brief Count the entries currently held by the collection.
     *
     * @return Number of entries.
     */
    std::size_t size() const noexcept {
        return values_.size();
    }

    /**
     * @brief Test whether the collection or range has zero length.
     *
     * @return True if the size is zero.
     */
    bool empty() const noexcept {
        return values_.empty();
    }

private:
    /**
     * @brief Reject an attempt to modify a frozen definition.
     */
    void ensureMutable() const {
        if (frozen_) {
            throw std::runtime_error("TypeCapabilities: committed behavior is immutable");
        }
    }

    std::unordered_map<std::type_index, std::shared_ptr<const TypeCapability>> values_{};
    bool frozen_{};
};

/**
 * @class TypeDefinition
 * @brief Base descriptor stored by TypeController.
 *
 * Custom type kinds can derive from this class, attach strongly typed metadata
 * through extensions, and expose optional behavior through capabilities.
 */
class TypeDefinition : public reflection::Reflectable {
private:
    ExtensionSet extensions_{};
    TypeCapabilities capabilities_{};
    bool frozen_{};

public:
    /**
     * @brief Constructs a draft with a stable registry key.
     */
    explicit TypeDefinition(TypeId typeId) : id{std::move(typeId)} {}

    /**
     * @brief Rebinds the read-only views to this copy and preserves its seal.
     */
    TypeDefinition(const TypeDefinition &other)
        : Reflectable{other}, extensions_{other.extensions_}, capabilities_{other.capabilities_},
          frozen_{other.frozen_}, id{other.id} {}

    /**
     * @brief A whole-object assignment must never reset a published descriptor.
     */
    TypeDefinition &operator=(const TypeDefinition &) = delete;

    /**
     * @brief Releases custom descriptor state.
     */
    ~TypeDefinition() override = default;

    const TypeId id{}; /**< Stable type identifier. */

    const ExtensionSet &extensions{extensions_}; /**< Read-only metadata view. No mutable reference escapes across freeze(). */

    const TypeCapabilities &capabilities{capabilities_}; /**< Read-only capability view. */

    /**
     * @brief Constructs a metadata entry while the descriptor is editable.
     */
    template <class Extension, class... Args>
    const Extension &addExtension(Args &&...args) {
        checkWritable();
        return extensions_.emplace<Extension>(std::forward<Args>(args)...);
    }

    /**
     * @brief Adds or replaces a typed behavior on a draft.
     */
    template <class Capability, class Implementation = Capability, class... Args>
    const Implementation &addCapability(Args &&...args) {
        checkWritable();
        return capabilities_.emplace<Capability, Implementation>(std::forward<Args>(args)...);
    }

    /**
     * @brief Finalizes the descriptor and freezes metadata and capabilities.
     *
     * This operation is owned by the framework. Derived descriptors may finish
     * their own state in onFreeze() before the public extension points become
     * immutable. Calling freeze() more than once is harmless.
     */
    void freeze() {
        if (frozen_) {
            return;
        }
        onFreeze();
        extensions_.freeze();
        capabilities_.freeze();
        frozen_ = true;
    }

    /**
     * @brief Reports whether the descriptor has been finalized.
     */
    bool frozen() const noexcept {
        return frozen_;
    }

protected:
    /**
     * @brief Metadata remains inspectable after publication.
     */
    void reflect(Properties &property) const override {
        property.bind<TypeDefinition>("name", [](const auto &t) -> const auto & { return t.id.name; });
        property.bind<TypeDefinition>("frozen", [](const auto &t) { return t.frozen(); });
        property.bind<TypeDefinition>("extensions", [](const auto &t) -> const auto & { return t.extensions_; });
        property.bind<TypeDefinition>("capabilities", [](const auto &t) -> const auto & { return t.capabilities_; });
    }

    /**
     * @brief Enforces the same seal for custom fields as for built-in descriptors.
     */
    void checkWritable() const final {
        if (frozen_) {
            throw std::logic_error("Cannot edit a frozen type");
        }
    }

    /**
     * @brief Hook invoked once by freeze() before extension points are frozen.
     */
    virtual void onFreeze() {}
};

/**
 * @enum PrimitiveSignedness
 * @brief Signedness category of a primitive type.
 */
enum class PrimitiveSignedness {
    NotApplicable, /**< Signedness does not apply to the primitive. */
    Signed, /**< Signed numeric primitive. */
    /**
     * @brief Unsigned numeric primitive.
     */
    Unsigned
};

/**
 * @enum Endianness
 * @brief Byte order used by a primitive representation.
 */
enum class Endianness {
    Native, /**< Target-native byte order. */
    Little, /**< Little-endian byte order. */
    /**
     * @brief Big-endian byte order.
     */
    Big
};

/**
 * @enum IntegerEncoding
 * @brief Conventional integer value encodings.
 */
enum class IntegerEncoding { PureBinary, TwosComplement, OnesComplement, SignMagnitude };

/**
 * @class PrimitiveRepresentation
 * @brief Base class for optional primitive representation descriptors.
 *
 * Custom representations must remain immutable once shared with a descriptor.
 * Languages may derive their own representation descriptor when the built-in
 * convenience representations do not describe the target format.
 */
class PrimitiveRepresentation {
public:
    /**
     * @brief Virtual destructor for custom representation descriptors.
     */
    virtual ~PrimitiveRepresentation() = default;
};

/**
 * @struct OpaqueRepresentation
 * @brief Opaque primitive representation with no additional format metadata.
 */
struct OpaqueRepresentation final : PrimitiveRepresentation {};

/**
 * @struct IntegerRepresentation
 * @brief Convenience descriptor for conventional integer representations.
 */
struct IntegerRepresentation final : PrimitiveRepresentation {
    const IntegerEncoding encoding{IntegerEncoding::TwosComplement}; /**< Integer value encoding. */

    const Endianness endianness{Endianness::Native}; /**< Byte order of the stored representation. */

    /**
     * @brief Constructs the default two's-complement native-endian representation.
     */
    IntegerRepresentation() = default;

    /**
     * @brief Constructs an integer representation.
     * @param valueEncoding Integer encoding.
     * @param valueEndianness Byte order.
     */
    IntegerRepresentation(IntegerEncoding valueEncoding, Endianness valueEndianness = Endianness::Native)
        : encoding{valueEncoding}, endianness{valueEndianness} {}
};

/**
 * @struct FloatingPointRepresentation
 * @brief Convenience descriptor for conventional binary floating-point formats.
 */
struct FloatingPointRepresentation final : PrimitiveRepresentation {
    const std::size_t exponentBits{}; /**< Number of exponent bits. */

    const std::size_t significandBits{}; /**< Number of significand bits. */

    const Endianness endianness{Endianness::Native}; /**< Byte order of the stored representation. */

    /**
     * @brief Constructs an empty/default floating-point descriptor.
     */
    FloatingPointRepresentation() = default;

    /**
     * @brief Constructs a floating-point representation.
     * @param exponent Number of exponent bits.
     * @param significand Number of significand bits.
     * @param valueEndianness Byte order.
     */
    FloatingPointRepresentation(
        std::size_t exponent, std::size_t significand, Endianness valueEndianness = Endianness::Native)
        : exponentBits{exponent}, significandBits{significand}, endianness{valueEndianness} {}
};

/**
 * @struct FixedPointRepresentation
 * @brief Convenience descriptor for conventional fixed-point formats.
 */
struct FixedPointRepresentation final : PrimitiveRepresentation {
    const std::size_t fractionalBits{}; /**< Number of fractional bits. */

    const Endianness endianness{Endianness::Native}; /**< Byte order of the stored representation. */

    /**
     * @brief Constructs an empty/default fixed-point descriptor.
     */
    FixedPointRepresentation() = default;

    /**
     * @brief Constructs a fixed-point representation.
     * @param fractional Number of fractional bits.
     * @param valueEndianness Byte order.
     */
    FixedPointRepresentation(std::size_t fractional, Endianness valueEndianness = Endianness::Native)
        : fractionalBits{fractional}, endianness{valueEndianness} {}
};

/**
 * @enum OverflowBehavior
 * @brief Overflow behavior associated with arithmetic semantics.
 */
enum class OverflowBehavior { Unspecified, Wrap, Trap, Saturate };

/**
 * @struct ArithmeticProperties
 * @brief Standard arithmetic metadata that can be attached through ExtensionSet.
 */
struct ArithmeticProperties {
    OverflowBehavior overflow{OverflowBehavior::Unspecified}; /**< Overflow policy for arithmetic operations. */
};

/**
 * @struct NumericProperties
 * @brief Standard numeric metadata that can be attached through ExtensionSet.
 */
struct NumericProperties {
    bool exact{true}; /**< Whether values represent exact quantities. */

    bool ordered{true}; /**< Whether values support an ordering relation. */
};

/**
 * @enum ConversionKind
 * @brief Classification of a registered conversion.
 */
enum class ConversionKind {
    Implicit, /**< May participate automatically in semantic resolution. */
    Explicit, /**< Requires an explicit language-level conversion. */
    /**
     * @brief Reinterprets representation according to language-defined semantics.
     */
    Bitcast
};

/**
 * @struct TypeConversion
 * @brief Registered directed conversion to another type.
 */
struct TypeConversion {
    TypeId target{}; /**< Target type of the directed conversion. */

    ConversionKind kind{ConversionKind::Explicit}; /**< Conversion category. */

    std::size_t rank{1}; /**< Relative conversion cost used by overload resolution. */

    ExtensionSet extensions{}; /**< Language-defined metadata attached to the conversion. */

    /**
     * @brief Reports whether this conversion may be inserted implicitly.
     * @return true when kind is ConversionKind::Implicit.
     */
    bool isImplicit() const noexcept {
        return kind == ConversionKind::Implicit;
    }
};

/**
 * @class PrimitiveType
 * @brief Built-in descriptor for primitive scalar types.
 */
class PrimitiveType final : public TypeDefinition {
private:
    std::size_t bits_{};
    std::size_t alignmentBits_{1};
    PrimitiveSignedness signedness_{PrimitiveSignedness::NotApplicable};
    std::shared_ptr<const PrimitiveRepresentation> representation_{std::make_shared<const OpaqueRepresentation>()};

public:
    /**
     * @brief Constructs a primitive draft. Its width must be set before registration.
     */
    explicit PrimitiveType(TypeId typeId = {}) : TypeDefinition{std::move(typeId)} {}

    /**
     * @brief Copies the values and binds the public read-only views to this object.
     */
    PrimitiveType(const PrimitiveType &other)
        : TypeDefinition{other}, bits_{other.bits_}, alignmentBits_{other.alignmentBits_},
          signedness_{other.signedness_}, representation_{other.representation_} {}

    const std::size_t &bits{bits_}; /**< Exact bit width. Use setBits() or set("bits", ...) on a draft. */

    const std::size_t &alignmentBits{alignmentBits_}; /**< Exact alignment in bits. */

    const PrimitiveSignedness &signedness{signedness_}; /**< Signedness of the primitive. */

    const std::shared_ptr<const PrimitiveRepresentation> &representation{representation_}; /**< Immutable description of the bit representation. */

    /**
     * @brief Rounds the width up to full bytes without overflowing.
     */
    std::size_t byteWidth() const noexcept {
        return bits_ / 8 + (bits_ % 8 != 0);
    }

    /**
     * @brief Sets an exact positive width while the descriptor is editable.
     */
    void setBits(std::size_t value) {
        checkWritable();
        if (!value) {
            throw std::invalid_argument("Bit width cannot be zero");
        }
        bits_ = value;
    }

    /**
     * @brief Sets the width in whole bytes, checking multiplication overflow.
     */
    void setSize(std::size_t bytes) {
        checkWritable();
        if (bytes > std::numeric_limits<std::size_t>::max() / 8) {
            throw std::invalid_argument("Invalid byte width");
        }
        setBits(bytes * 8);
    }

    /**
     * @brief Sets a non-zero alignment, including non-power-of-two layouts.
     */
    void setAlignmentBits(std::size_t value) {
        checkWritable();
        if (!value) {
            throw std::invalid_argument("Alignment cannot be zero");
        }
        alignmentBits_ = value;
    }

    /**
     * @brief Updates the signedness of a draft.
     */
    void setSignedness(PrimitiveSignedness value) {
        checkWritable();
        if (value != PrimitiveSignedness::Signed && value != PrimitiveSignedness::Unsigned &&
            value != PrimitiveSignedness::NotApplicable) {
            throw std::invalid_argument("Invalid primitive signedness");
        }
        signedness_ = value;
    }

    /**
     * @brief Attaches a non-null immutable representation.
     */
    void setRepresentation(std::shared_ptr<const PrimitiveRepresentation> value) {
        checkWritable();
        if (!value) {
            throw std::invalid_argument("Missing primitive representation");
        }
        representation_ = std::move(value);
    }

protected:
    /**
     * @brief Uses the same checked setters for C++ builders and reflection.
     */
    void reflect(Properties &property) const override {
        TypeDefinition::reflect(property);
        property.bind<PrimitiveType>(
            "bits", [](const auto &t) { return t.bits_; }, [](auto &t, auto value) { t.setBits(value); });
        property.bind<PrimitiveType>(
            "size", [](const auto &t) { return t.byteWidth(); }, [](auto &t, auto value) { t.setSize(value); });
        property.bind<PrimitiveType>(
            "alignmentBits",
            [](const auto &t) { return t.alignmentBits_; },
            [](auto &t, auto value) { t.setAlignmentBits(value); });
        property.bind<PrimitiveType>(
            "signedness",
            [](const auto &t) { return t.signedness_; },
            [](auto &t, auto value) { t.setSignedness(value); });
        property.bind<PrimitiveType>(
            "representation",
            [](const auto &t) { return t.representation_; },
            [](auto &t, const auto &value) { t.setRepresentation(value); });
    }
};

} // namespace qilarium::assets::types

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_TYPE_HPP
