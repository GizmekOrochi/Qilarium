/**
 * @file StructType.cpp
 * @brief Implementation of StructType in the aggregate module.
 *
 * @see qilarium/assets/types/aggregate/StructType.hpp
 */

#include "qilarium/assets/types/aggregate/StructType.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace qilarium::assets::types::aggregate {
namespace {

/**
 * @brief Implements the `alignUp` operation.
 *
 * @param value Value supplied for `value`.
 * @param alignment Value supplied for `alignment`.
 * @return Value produced by the operation.
 */
std::size_t alignUp(std::size_t value, std::size_t alignment) {
    if (alignment == 0) {
        throw std::runtime_error("NaturalStructLayout: zero alignment");
    }
    const std::size_t remainder{value % alignment};
    if (remainder == 0) {
        return value;
    }
    const std::size_t padding{alignment - remainder};
    if (value > std::numeric_limits<std::size_t>::max() - padding) {
        throw std::runtime_error("NaturalStructLayout: layout size overflow");
    }
    return value + padding;
}

/**
 * @brief Returns the value required by `requireComposition`.
 *
 * @param type Value supplied for `type`.
 * @param owner Value supplied for `owner`.
 * @return Value produced by the operation.
 */
const CompositionCapability &requireComposition(const TypeDefinition &type, const char *owner) {
    const auto *composition{type.capabilities.get<CompositionCapability>()};
    if (!composition) {
        throw std::runtime_error(std::string{owner} + ": type '" + type.id.name + "' has no composition capability");
    }
    return *composition;
}

} // namespace

/**
 * @brief Constructs a `StructType` instance.
 *
 * @param id Value supplied for `id`.
 */
StructType::StructType(TypeId id) : TypeDefinition{std::move(id)} {
    addCapability<CompositionCapability, StructComposition>();
    addCapability<LayoutCapability, NaturalStructLayout>();
    addCapability<MemberCapability, NamedMemberAccess>();
}

void StructType::setFields(const std::vector<TypeComponent> &fields) {
    checkWritable();
    std::unordered_set<std::string_view> names{};
    names.reserve(fields.size());
    for (const auto &field : fields) {
        if (field.name.empty() || !field.type.valid()) {
            throw std::invalid_argument("A struct field requires a name and a type");
        }
        if (!names.insert(field.name).second) {
            throw std::invalid_argument("Duplicate field '" + field.name + "'");
        }
    }
    // A caller can keep a pointer into an rvalue vector. Copy its elements into
    // private storage so such a pointer cannot mutate a frozen descriptor.
    auto snapshot{fields};
    fields_.swap(snapshot);
}

void StructType::validateFields(const TypeController &types) {
    for (auto &field : fields_) {
        auto resolved{types.canonical(field.type)};
        if (resolved != id && !types.isDeclared(resolved)) {
            throw std::runtime_error("Unknown field type '" + field.type.name + "' for '" + field.name + "'");
        }
        if (resolved != field.type) {
            checkWritable();
            field.type = std::move(resolved);
        }
    }
}

void StructType::onFreeze() {
    for (auto &field : fields_) {
        field.extensions.freeze();
    }
}

/**
 * @brief Returns the value exposed by `components`.
 *
 * @param type Value supplied for `type`.
 * @return Value produced by the operation.
 */
std::span<const TypeComponent> StructComposition::components(const TypeDefinition &type) const {
    const auto *structure{dynamic_cast<const StructType *>(&type)};
    if (!structure) {
        throw std::runtime_error("StructComposition: capability attached to a non-StructType descriptor");
    }
    return structure->fields();
}

/**
 * @brief Computes the result of `compute`.
 *
 * @param context Value supplied for `context`.
 * @param type Value supplied for `type`.
 * @return Value produced by the operation.
 */
TypeLayout NaturalStructLayout::compute(const LayoutContext &context, const TypeDefinition &type) const {
    const auto &composition{requireComposition(type, "NaturalStructLayout")};
    const auto components{composition.components(type)};

    TypeLayout result{};
    result.alignmentBits = 1;
    result.components.reserve(components.size());

    std::size_t cursorBits{};
    for (std::size_t index{}; index < components.size(); ++index) {
        const TypeLayout child{context.layoutOf(components[index].type)};
        cursorBits = alignUp(cursorBits, child.alignmentBits);
        result.components.push_back(ComponentLayout{index, cursorBits, child.bitSize, child.alignmentBits});
        if (cursorBits > std::numeric_limits<std::size_t>::max() - child.bitSize) {
            throw std::runtime_error("NaturalStructLayout: layout size overflow");
        }
        cursorBits += child.bitSize;
        result.alignmentBits = std::max(result.alignmentBits, child.alignmentBits);
    }

    result.bitSize = alignUp(cursorBits, result.alignmentBits);
    return result;
}

/**
 * @brief Finds the value requested by `findMember`.
 *
 * @param type Value supplied for `type`.
 * @param name Value supplied for `name`.
 * @return Value produced by the operation.
 */
std::optional<TypeMember> NamedMemberAccess::findMember(const TypeDefinition &type, std::string_view name) const {
    const auto &composition{requireComposition(type, "NamedMemberAccess")};
    const auto components{composition.components(type)};
    for (std::size_t index{}; index < components.size(); ++index) {
        if (components[index].name == name) {
            return TypeMember{&components[index], index};
        }
    }
    return std::nullopt;
}

/**
 * @brief Constructs a `StructBuilder` instance.
 *
 * @param types Value supplied for `types`.
 * @param id Value supplied for `id`.
 */
StructBuilder::StructBuilder(TypeController &types, TypeId id) : types_{&types}, type_{std::move(id)} {}

/**
 * @brief Implements the `field` operation.
 *
 * @param name Value supplied for `name`.
 * @param type Value supplied for `type`.
 * @return Value produced by the operation.
 */
StructBuilder &StructBuilder::field(std::string name, TypeId type) {
    if (type_.frozen()) {
        throw std::logic_error("Cannot edit a frozen struct");
    }
    if (name.empty()) {
        throw std::runtime_error("StructBuilder::field: field name cannot be empty");
    }
    if (!type.valid()) {
        throw std::runtime_error("StructBuilder::field: field type cannot be empty");
    }
    if (std::any_of(type_.fields_.begin(), type_.fields_.end(), [&](const TypeComponent &field) {
            return field.name == name;
        })) {
        throw std::runtime_error("StructBuilder::field: duplicate field '" + name + "'");
    }
    type_.fields_.push_back(TypeComponent{std::move(name), std::move(type), {}});
    return *this;
}

/**
 * @brief Implements the `commit` operation.
 *
 * @return Value produced by the operation.
 */
registry::RegisterStatus StructBuilder::commit() {
    if (!types_) {
        throw std::runtime_error("StructBuilder::commit: builder has no TypeController");
    }

    return types_->registerType(std::make_unique<StructType>(std::move(type_)));
}

} // namespace qilarium::assets::types::aggregate
