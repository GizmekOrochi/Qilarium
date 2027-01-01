/**
 * @file PackedTypes.cpp
 * @brief Contiguous and explicitly positioned fields share one layout validator.
 */
#include <internal/qilarium/language/features/Contributions.hpp>
#include <qilarium/assets/types/aggregate/StructType.hpp>

#include <algorithm>
#include <cctype>
#include <set>

namespace qilarium::language::features {
namespace {
using namespace assets::types;
using namespace detail;

struct PackedComponents {
    std::vector<TypeComponent> fields{};
    TypeLayout layout{};
};

class PackedComposition final : public CompositionCapability {
public:
    std::span<const TypeComponent> components(const TypeDefinition &type) const override {
        return type.extensions.get<PackedComponents>()->fields;
    }
};

class PackedLayout final : public LayoutCapability {
public:
    TypeLayout compute(const LayoutContext &, const TypeDefinition &type) const override {
        return type.extensions.get<PackedComponents>()->layout;
    }
};

void installFields(BuildContext &c, const Descriptor &d, const std::vector<BitField> &members,
                   std::size_t width, std::size_t alignment) {
    if (members.empty() || members.size() > 1024 || !width || width > 1048576 || !alignment) {
        throw std::invalid_argument("Invalid packed primitive layout for " + d.name());
    }
    PackedComponents schema{};
    schema.layout.alignmentBits = alignment;
    schema.layout.bitSize = width;
    std::set<std::string> seen{};
    std::map<std::size_t, std::size_t> ranges{};
    for (const auto &[name, type, offset] : members) {
        if (name.empty() || !(std::isalpha(static_cast<unsigned char>(name.front())) || name.front() == '_') ||
            !std::all_of(name.begin(), name.end(), [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; }) ||
            !seen.insert(name).second) {
            throw std::invalid_argument("Invalid or duplicate packed member " + name);
        }
        const auto &child{c.types().requirePrimitive(type)};
        auto semantics{child.extensions.get<ScalarSemantics>()};
        if ((semantics && semantics->format == ScalarFormat::Text) ||
            c.isRole(TypeRole::Handle, type) || c.isRole(TypeRole::Pointer, type)) {
            throw std::invalid_argument("Packed components require a bit-backed scalar representation");
        }
        if (offset > width || child.bits > width - offset) {
            throw std::invalid_argument("Member exceeds primitive width: " + name);
        }
        auto end{offset + child.bits};
        auto next{ranges.lower_bound(offset)};
        if ((next != ranges.end() && end > next->first) ||
            (next != ranges.begin() && std::prev(next)->second > offset)) {
            throw std::invalid_argument("Overlapping packed member " + name);
        }
        ranges.emplace(offset, end);
        schema.layout.components.push_back({schema.fields.size(), offset, child.bits, 1});
        schema.fields.push_back({name, child.id});
    }
    c.types().definePrimitive(d.name()).bits(width).alignmentBits(alignment)
        .extension<PackedComponents>(std::move(schema))
        .capability<CompositionCapability, PackedComposition>()
        .capability<LayoutCapability, PackedLayout>()
        .capability<MemberCapability, aggregate::NamedMemberAccess>()
        .commit();
}
} // namespace

Feature packedPrimitiveFeature(std::string name, std::string component, std::vector<std::string> members) {
    return contribution(std::move(name), {component}, [](BuildContext &c, const Descriptor &d) {
        auto type{option<std::string>(d, "component")};
        auto members{option<std::vector<std::string>>(d, "members")};
        auto width{c.types().requirePrimitive(type).bits};
        if (members.empty() || members.size() > 1024 || width > 1048576 / members.size()) {
            throw std::invalid_argument("Invalid packed primitive extent");
        }
        std::vector<BitField> fields{};
        for (const auto &member : members) {
            fields.push_back({member, type, fields.size() * width});
        }
        installFields(c, d, fields, width * fields.size(), 1);
    }, {{"component", component}, {"members", std::move(members)}});
}

Feature layoutPrimitiveFeature(std::string name, std::size_t bits, std::size_t alignment, std::vector<BitField> fields) {
    Dependencies deps{};
    std::vector<std::string> names{};
    for (const auto &field : fields) {
        names.push_back(field.name);
        if (std::find(deps.begin(), deps.end(), field.type) == deps.end()) {
            deps.push_back(field.type);
        }
    }
    return contribution(std::move(name), std::move(deps), [fields = std::move(fields)](BuildContext &c, const Descriptor &d) {
        auto width{option<std::size_t>(d, "bits")};
        if (option<std::size_t>(d, "size") != width / 8 + (width % 8 != 0)) {
            throw std::invalid_argument("Inconsistent layout size");
        }
        installFields(c, d, fields, width, option<std::size_t>(d, "alignmentBits"));
    }, {{"bits", bits}, {"size", bits / 8 + (bits % 8 != 0)}, {"alignmentBits", alignment},
        {"members", std::move(names)}});
}

Feature codecPrimitiveFeature(std::string name, std::size_t bits, std::size_t alignment, Codec codec) {
    if (codec.source.empty() || codec.encode.empty() || codec.decode.empty()) {
        throw std::invalid_argument("Incomplete primitive codec");
    }
    return contribution(std::move(name), {codec.source, "call", "conversion"}, [](BuildContext &c, const Descriptor &d) {
        auto width{option<std::size_t>(d, "bits")};
        auto align{option<std::size_t>(d, "alignmentBits")};
        if (!width || width > 1048576 || !align || option<std::size_t>(d, "size") != (width + 7) / 8) {
            throw std::invalid_argument("Invalid codec layout");
        }
        Codec codec{option<std::string>(d, "source"), option<std::string>(d, "encode"), option<std::string>(d, "decode")};
        auto source{c.types().requireType(TypeId{codec.source}).id};
        TypeId custom{d.name()};
        c.types().definePrimitive(d.name()).bits(width).alignmentBits(align).extension<Codec>(codec).commit();
        ExtensionSet metadata{};
        metadata.set(codec);
        c.types().registerConversion(source, custom, ConversionKind::Implicit, 1, metadata);
        c.types().registerConversion(custom, source, ConversionKind::Explicit, 1, metadata);
    }, {{"bits", bits}, {"size", bits / 8 + (bits % 8 != 0)}, {"alignmentBits", alignment},
        {"source", codec.source}, {"encode", codec.encode}, {"decode", codec.decode}});
}
} // namespace qilarium::language::features
