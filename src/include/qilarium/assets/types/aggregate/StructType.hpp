/**
 * @file StructType.hpp
 * @brief Reference complex type: an ordered collection of named fields.
 *
 * Declares StructType, StructComposition, NaturalStructLayout, NamedMemberAccess, StructBuilder.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_AGGREGATE_STRUCTTYPE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_AGGREGATE_STRUCTTYPE_HPP

#include "qilarium/assets/types/TypeController.hpp"
#include "qilarium/assets/types/model/Capabilities.hpp"

#include <string_view>
#include <vector>

namespace qilarium::assets::types::aggregate {

/**
 * @class StructType
 * @brief Reference complex type: an ordered collection of named fields.
 */
class StructType final : public TypeDefinition {
public:
    /**
     * @brief Constructs a `StructType` instance.
     *
     * @param id Identifier assigned to the structure under construction.
     */
    explicit StructType(TypeId id);

    /**
     * @brief Copies field storage even for rvalues, preserving a frozen source.
     */
    StructType(const StructType &) = default;

    /**
     * @brief Replaces a draft's complete ordered composition after validation.
     * @throws std::invalid_argument for empty names, invalid ids or duplicate names.
     * @details Type references are resolved against the destination registry on commit.
     */
    void setFields(const std::vector<TypeComponent> &fields);

    /**
     * @brief Inspect fields in their declaration order.
     */
    std::span<const TypeComponent> fields() const noexcept {
        return fields_;
    }

protected:
    /**
     * @brief Field descriptions are returned by value, never as a mutable view.
     */
    void reflect(Properties &property) const override {
        TypeDefinition::reflect(property);
        property.bind<StructType>(
            "fields",
            [](const auto &t) -> const auto & { return t.fields_; },
            [](auto &t, const auto &fields) { t.setFields(fields); });
    }

private:
    friend class StructBuilder;
    friend class qilarium::assets::types::TypeController;

    /**
     * @brief Resolves aliases and checks declared field types before publication.
     */
    void validateFields(const TypeController &types);

    /**
     * @brief Seals field metadata even if a draft is frozen outside a builder.
     */
    void onFreeze() override;
    std::vector<TypeComponent> fields_{};
};

/**
 * @class StructComposition
 * @brief Exposes StructType fields through the generic composition interface.
 */
class StructComposition final : public CompositionCapability {
public:
    /**
     * @brief Inspect the ordered components of the aggregate type.
     *
     * @param type Type definition or identifier used to select the representation.
     */
    std::span<const TypeComponent> components(const TypeDefinition &type) const override;
};

/**
 * @class NaturalStructLayout
 * @brief Conventional ordered aggregate layout with alignment and tail padding.
 */
class NaturalStructLayout final : public LayoutCapability {
public:
    /**
     * @brief Compute bit size, alignment and component positions for the given type.
     *
     * @param context Active context for the operation and its nested requests.
     * @param type Type definition or identifier used to select the representation.
     * @return Layout expressed in bits, including the required alignment.
     */
    TypeLayout compute(const LayoutContext &context, const TypeDefinition &type) const override;
};

/**
 * @class NamedMemberAccess
 * @brief Named field lookup implemented through CompositionCapability.
 */
class NamedMemberAccess final : public MemberCapability {
public:
    /**
     * @brief Look up a member by its declared name.
     *
     * @param type Type definition or identifier used to select the representation.
     * @param name Name used to identify the entry.
     */
    std::optional<TypeMember> findMember(const TypeDefinition &type, std::string_view name) const override;
};

/**
 * @class StructBuilder
 * @brief Convenience builder for the reference StructType implementation.
 */
class StructBuilder final {
public:
    /**
     * @brief Constructs a `StructBuilder` instance.
     *
     * @param types Registry providing type definitions and aliases.
     * @param id Identifier assigned to the structure under construction.
     */
    StructBuilder(TypeController &types, TypeId id);

    /**
     * @brief Constructs a `StructBuilder` instance.
     *
     * @param types Registry providing type definitions and aliases.
     * @param name Name used to identify the entry.
     */
    StructBuilder(TypeController &types, std::string name) : StructBuilder{types, TypeId{std::move(name)}} {}

    /**
     * @brief Append a named field with the supplied type.
     *
     * @param name Name used to identify the entry.
     * @param type Type definition or identifier used to select the representation.
     * @return This builder, ready for another field or commit().
     */
    StructBuilder &field(std::string name, TypeId type);

    /**
     * @brief Attach a typed extension to the structure under construction.
     *
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return This builder with the new structure extension.
     */
    template <typename Extension, typename... Args>
    StructBuilder &extension(Args &&...args) {
        type_.addExtension<Extension>(std::forward<Args>(args)...);
        return *this;
    }

    /**
     * @brief Attach metadata to an existing named field.
     *
     * @param fieldName Name of an existing field in this structure.
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return This builder with the updated field metadata.
     */
    template <typename Extension, typename... Args>
    StructBuilder &fieldExtension(std::string_view fieldName, Args &&...args) {
        for (auto &field : type_.fields_) {
            if (field.name == fieldName) {
                field.extensions.emplace<Extension>(std::forward<Args>(args)...);
                return *this;
            }
        }
        throw std::runtime_error("StructBuilder::fieldExtension: unknown field '" + std::string{fieldName} + "'");
    }

    /**
     * @brief Install a capability implementation on the pending structure.
     *
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return This builder with the new capability.
     */
    template <typename Capability, typename Implementation = Capability, typename... Args>
    StructBuilder &capability(Args &&...args) {
        type_.addCapability<Capability, Implementation>(std::forward<Args>(args)...);
        return *this;
    }

    /**
     * @brief Inspect the structure currently held by the builder.
     */
    const StructType &definition() const noexcept {
        return type_;
    }

    /**
     * @brief Provides editable draft access before commit.
     */
    StructType &definition() noexcept {
        return type_;
    }

    /**
     * @brief Register the completed structure with the type controller.
     *
     * @return Registry status for the completed structure.
     */
    registry::RegisterStatus commit();

private:
    TypeController *types_{};
    StructType type_;
};

/**
 * @brief Begin a structure definition in the selected type registry.
 *
 * @param types Registry providing type definitions and aliases.
 * @param id Identifier assigned to the structure under construction.
 * @return A builder associated with this registry and type ID.
 */
inline StructBuilder defineStruct(TypeController &types, TypeId id) {
    return StructBuilder{types, std::move(id)};
}

/**
 * @brief Begin a structure definition in the selected type registry.
 *
 * @param types Registry providing type definitions and aliases.
 * @param name Name used to identify the entry.
 * @return A builder associated with this registry and type ID.
 */
inline StructBuilder defineStruct(TypeController &types, std::string name) {
    return StructBuilder{types, std::move(name)};
}

} // namespace qilarium::assets::types::aggregate

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_TYPES_AGGREGATE_STRUCTTYPE_HPP
