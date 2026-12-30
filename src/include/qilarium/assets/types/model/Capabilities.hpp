/**
 * @file Capabilities.hpp
 * @brief A named or anonymous logical component of a complex type.
 *
 * Declares TypeComponent, CompositionCapability, ComponentLayout, TypeLayout, LayoutContext, LayoutCapability.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_CAPABILITIES_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_CAPABILITIES_HPP

#include "qilarium/assets/types/model/Type.hpp"
#include "qilarium/assets/types/model/Storage.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace qilarium::assets::types {

class TypeController;

/**
 * @struct TypeComponent
 * @brief A named or anonymous logical component of a complex type.
 */
struct TypeComponent {
    std::string name{};
    TypeId type{};
    ExtensionSet extensions{};
};

/**
 * @class CompositionCapability
 * @brief Behavior for types that expose logical child components.
 */
class CompositionCapability : public TypeCapability {
public:
    /**
     * @brief Destroys the `CompositionCapability` instance.
     */
    virtual ~CompositionCapability() = default;

    /**
     * @brief Inspect the ordered components of the aggregate type.
     *
     * @param type Type definition or identifier used to select the representation.
     */
    virtual std::span<const TypeComponent> components(const TypeDefinition &type) const = 0;
};

/**
 * @struct ComponentLayout
 * @brief Layout of one logical component, expressed in bits.
 */
struct ComponentLayout {
    std::size_t componentIndex{};
    std::size_t bitOffset{};
    std::size_t bitSize{};
    std::size_t alignmentBits{1};

    /**
     * @brief Byte offset rounded down. Meaningful only for byte-aligned components.
     */
    std::size_t byteOffset() const noexcept {
        return bitOffset / 8U;
    }

    /**
     * @brief Storage size rounded up to full bytes.
     */
    std::size_t sizeBytes() const noexcept {
        return (bitSize + 7U) / 8U;
    }

    /**
     * @brief Alignment rounded up to full bytes.
     */
    std::size_t alignmentBytes() const noexcept {
        return (alignmentBits + 7U) / 8U;
    }

    /**
     * @brief True when this component starts on a byte boundary.
     */
    bool byteAligned() const noexcept {
        return bitOffset % 8U == 0U;
    }
};

/**
 * @struct TypeLayout
 * @brief Layout produced by the active layout semantics for a type.
 */
struct TypeLayout {
    std::size_t bitSize{};
    std::size_t alignmentBits{1};
    std::vector<ComponentLayout> components{};
    ExtensionSet extensions{};

    /**
     * @brief Storage size rounded up to full bytes.
     */
    std::size_t sizeBytes() const noexcept {
        return (bitSize + 7U) / 8U;
    }

    /**
     * @brief Alignment rounded up to full bytes.
     */
    std::size_t alignmentBytes() const noexcept {
        return (alignmentBits + 7U) / 8U;
    }

    /**
     * @brief True when both size and alignment are byte-addressable.
     */
    bool byteAddressable() const noexcept {
        return bitSize % 8U == 0U && alignmentBits % 8U == 0U;
    }
};

/**
 * @class LayoutContext
 * @brief Recursive layout context passed to custom layout behaviors.
 */
class LayoutContext {
public:
    /**
     * @brief Destroys the `LayoutContext` instance.
     */
    virtual ~LayoutContext() = default;

    /**
     * @brief Access the type registry backing this controller.
     */
    virtual const TypeController &types() const noexcept = 0;

    /**
     * @brief Obtain the layout used for the requested type.
     *
     * @param type Type definition or identifier used to select the representation.
     * @return Bit layout resolved for the supplied type.
     */
    virtual TypeLayout layoutOf(const TypeId &type) const = 0;
};

/**
 * @class LayoutCapability
 * @brief Behavior for a type that can produce a bit layout.
 */
class LayoutCapability : public TypeCapability {
public:
    /**
     * @brief Destroys the `LayoutCapability` instance.
     */
    virtual ~LayoutCapability() = default;

    /**
     * @brief Compute bit size, alignment and component positions for the given type.
     *
     * @param context Active context for the operation and its nested requests.
     * @param type Type definition or identifier used to select the representation.
     * @return Layout expressed in bits, including the required alignment.
     */
    virtual TypeLayout compute(const LayoutContext &context, const TypeDefinition &type) const = 0;
};

/**
 * @class StorageContext
 * @brief Low-level storage context exposed to custom type storage behavior.
 *
 * The context represents one bounded storage operation. Raw loadBits/storeBits
 * requests made by a StorageCapability must stay inside the TypeLayout
 * range of the value currently being loaded or stored. layoutOf() participates
 * in the same layout-resolution session, so repeated nested layout queries reuse
 * one recursion guard and cache.
 */
class StorageContext {
public:
    /**
     * @brief Destroys the `StorageContext` instance.
     */
    virtual ~StorageContext() = default;

    /**
     * @brief Access the type registry backing this controller.
     */
    virtual const TypeController &types() const noexcept = 0;

    /**
     * @brief Obtain the layout used for the requested type.
     *
     * @param type Type definition or identifier used to select the representation.
     * @return Bit layout resolved for the supplied type.
     */
    virtual TypeLayout layoutOf(const TypeId &type) const = 0;

    /**
     * @brief Read an exact bit interval from the backing store.
     *
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param bitSize Number of addressable bits in the requested range.
     * @return Copy of the requested bit interval.
     */
    virtual BitValue loadBits(const BitStorage &storage, BitAddress address, std::size_t bitSize) const = 0;

    /**
     * @brief Stores data through `storeBits`.
     *
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    virtual void storeBits(BitStorage &storage, BitAddress address, const BitValue &value) const = 0;
};

/**
 * @class StorageCapability
 * @brief Customizes how a type's exact bits are loaded from and stored to bit storage.
 *
 * A type has one bit width: the bits declared by the type are the real bits it
 * occupies. StorageCapability may transform or validate those bits while loading
 * and storing them, but it does not introduce a second bit width.
 * Raw storage access goes through StorageContext and is bounded to the TypeLayout
 * range assigned to the current value.
 */
class StorageCapability : public TypeCapability {
public:
    /**
     * @brief Destroys the `StorageCapability` instance.
     */
    virtual ~StorageCapability() = default;

    /**
     * @brief Decode a value according to the requested type's storage rules.
     *
     * @param context Active context for the operation and its nested requests.
     * @param type Type definition or identifier used to select the representation.
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @return Bit representation decoded by the selected storage policy.
     */
    virtual BitValue
    load(const StorageContext &context, const TypeDefinition &type, const BitStorage &storage, BitAddress address)
        const = 0;

    /**
     * @brief Stores data through `store`.
     *
     * @param context Active context for the operation and its nested requests.
     * @param type Type definition or identifier used to select the representation.
     * @param storage Backing store used to read or write the bit sequence.
     * @param address Starting address, expressed in bits.
     * @param value Value to store or convert.
     */
    virtual void store(
        const StorageContext &context,
        const TypeDefinition &type,
        BitStorage &storage,
        BitAddress address,
        const BitValue &value) const = 0;
};

/**
 * @struct TypeMember
 * @brief Non-owning semantic member view exposed by a type.
 *
 * Members need not correspond to storage fields. The component pointer remains
 * valid only while the owning TypeDefinition remains alive and unchanged. In
 * normal finalized type configurations this means the view may be used for the
 * lifetime of the owning TypeController.
 */
struct TypeMember {
    const TypeComponent *component{};
    std::size_t componentIndex{};

    /**
     * @brief Member name from the underlying component.
     */
    std::string_view name() const noexcept {
        return component ? std::string_view{component->name} : std::string_view{};
    }

    /**
     * @brief Member type from the underlying component.
     */
    const TypeId &type() const {
        if (!component) {
            throw std::runtime_error("TypeMember::type: member has no component");
        }
        return component->type;
    }

    /**
     * @brief Typed metadata attached to the underlying component.
     */
    const ExtensionSet &extensions() const {
        if (!component) {
            throw std::runtime_error("TypeMember::extensions: member has no component");
        }
        return component->extensions;
    }
};

/**
 * @class MemberCapability
 * @brief Behavior for named member lookup.
 */
class MemberCapability : public TypeCapability {
public:
    /**
     * @brief Destroys the `MemberCapability` instance.
     */
    virtual ~MemberCapability() = default;

    /**
     * @brief Look up a member by its declared name.
     *
     * @param type Type definition or identifier used to select the representation.
     * @param name Name used to identify the entry.
     */
    virtual std::optional<TypeMember> findMember(const TypeDefinition &type, std::string_view name) const = 0;
};

} // namespace qilarium::assets::types

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_MODEL_CAPABILITIES_HPP
