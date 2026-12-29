/**
 * @file feature_reflection_tests.cpp
 * @brief Reflection across engine snapshots, Atomic, Essentials and type descriptors.
 */
#include "tester.hpp"

#include <Qilarium.hpp>
#include <limits>

namespace {

using qilarium::controllers::EngineController;
using qilarium::controllers::EngineFeature;
namespace atomic = qilarium::assets::atomic;
namespace types = qilarium::assets::types;

/// @brief Checks an expected exception without swallowing unrelated failures.
template <class Error, class Fn>
bool fails(Fn fn) {
    try {
        fn();
    } catch (const Error &) {
        return true;
    }
    return false;
}

/// @brief A configurable feature whose installer reads the installed revision.
struct IntegerFeature final : EngineFeature {
    /// @brief Declares the integer size and its matching capability.
    IntegerFeature() : EngineFeature{"int"} {
        property("size", std::size_t{4});
        property("signed", true);
        onInstall([](EngineController &engine, const EngineFeature &definition) {
            const auto width{std::any_cast<std::size_t>(definition.get("size"))};
            engine.registerCapability("width." + std::to_string(width));
        });
    }
};

} // namespace

/// @brief Built-in and user-defined properties are discoverable together.
TEST(FeatureReflection, ListsDescriptorAndCustomFields) {
    const IntegerFeature f{};
    CHECK(
        (f.get() ==
         std::vector<std::string>{
             "name", "version", "description", "capabilities", "requiredCapabilities", "conflicts", "size", "signed"}));
    CHECK(std::any_cast<std::string>(f.get("name")) == "int");
}

/// @brief The legacy fluent API and reflection address the same state.
TEST(FeatureReflection, UsesOriginalSetters) {
    IntegerFeature f{};
    f.description("initial");
    CHECK(std::any_cast<std::string>(f.get("description")) == "initial");
    f.set("description", std::string{"new"});
    f.set("version", std::string{"1.0"});
    CHECK(f.description() == "new");
    CHECK(f.version() == "1.0");
    const auto copy{f};
    CHECK(fails<std::runtime_error>([&] { f.set("version", std::string{}); }));
    CHECK(fails<std::logic_error>([&] { f.set("name", std::string{"other"}); }));
    CHECK(fails<std::logic_error>([&] { f.set("capabilities", std::vector<std::string>{}); }));
    CHECK(fails<std::invalid_argument>([&] { f.set("size", false); }));
    CHECK(f.sameDefinition(copy));
}

/// @brief Assigning the descriptor preserves custom fields and splits revisions on write.
TEST(FeatureReflection, AssignmentAndRevision) {
    IntegerFeature source{};
    EngineFeature copy{"dest"};
    copy = source;
    CHECK(copy.sameDefinition(source));
    copy.set("signed", false);
    CHECK(!copy.sameDefinition(source));
    CHECK(std::any_cast<bool>(source.get("signed")));
    CHECK(!std::any_cast<bool>(copy.get("signed")));
}

/// @brief Installed definitions survive restore and isolate later draft edits.
TEST(FeatureReflection, ImmutableInstalledCopy) {
    EngineController engine{};
    auto before{engine.snapshot()};
    IntegerFeature f{};
    engine.install(f);
    f.set("size", std::size_t{8});
    const auto installed{engine.feature("int")};
    CHECK(engine.hasCapability("width.4"));
    CHECK(!installed->sameDefinition(f));
    engine.restore(before);
    CHECK(fails<std::out_of_range>([&] { (void)engine.feature("int"); }));
    CHECK(std::any_cast<std::size_t>(installed->get("size")) == 4);
}

/// @brief The installer observes the included variant even after its source is destroyed.
TEST(FeatureReflection, InstallsVariantThroughDependency) {
    EngineController engine{};
    EngineFeature parent{"language"};
    {
        auto variant{IntegerFeature{}.derived("wide")};
        variant.set("size", std::size_t{8});
        parent.include(variant);
        variant.set("size", std::size_t{2});
    }
    engine.install(parent);
    CHECK(engine.hasCapability("width.8"));
    CHECK(!engine.hasCapability("width.2"));
    CHECK(std::any_cast<std::size_t>(engine.feature("wide")->get("size")) == 8);
}

/// @brief The existing transaction rolls back changes from configured installers.
TEST(FeatureReflection, FailedInstallerRollsBack) {
    EngineController engine{};
    IntegerFeature f{};
    f.onInstall([](EngineController &, const EngineFeature &d) { (void)d.get("missing"); });
    CHECK(fails<std::out_of_range>([&] { engine.install(f); }));
    CHECK(!engine.hasFeature("int"));
    CHECK(!engine.hasCapability("width.4"));
}

/// @brief The parser uses the new node kind and precedence at registration time.
TEST(FeatureReflection, ChangesActualParseAndEvaluation) {
    atomic::literals::IntegerLiteralAtomic literal{};
    literal.set("nodeKind", std::string{"MyNumber"});
    atomic::operations::AddOperationAtomic plus{};
    plus.set("precedence", 30);
    CHECK(plus.info().precedence == 30);
    EngineController engine{};
    atomic::AtomicController atoms{engine};
    atoms.use(literal);
    atoms.use(plus);
    atoms.use(atomic::operations::MultiplyOperationAtomic{});
    plus.set("precedence", 10);
    CHECK(engine.parse("42")->kind() == "MyNumber");
    CHECK(engine.eval(*engine.parse("2 + 3 * 4")).asInt() == 20);
}

/// @brief Invalid parser settings do not partially change a descriptor.
TEST(FeatureReflection, ValidatesParserSettings) {
    atomic::operations::AddOperationAtomic plus{};
    CHECK(fails<std::invalid_argument>([&] { plus.set("precedence", -1); }));
    CHECK(fails<std::invalid_argument>([&] { plus.set("precedence", std::numeric_limits<int>::max()); }));
    CHECK(std::any_cast<int>(plus.get("precedence")) == 10);
    atomic::literals::IntegerLiteralAtomic literal{};
    CHECK(fails<std::invalid_argument>([&] { literal.set("nodeKind", std::string{}); }));
    CHECK(std::any_cast<std::string>(literal.get("nodeKind")) == literal.info().nodeKind);
}

/// @brief Read-only metadata is consistent through the common interface.
TEST(FeatureReflection, EssentialsInfo) {
    qilarium::assets::essentials::controlflow::IfStatementsFeature f{};
    qilarium::reflection::Reflectable &view{f};
    CHECK(std::any_cast<std::string>(view.get("id")) == f.info().id);
    CHECK(std::any_cast<std::vector<std::string>>(view.get("nodeKinds")) == f.info().nodeKinds);
    CHECK(fails<std::logic_error>([&] { view.set("id", std::string{"renamed"}); }));
}

/// @brief Byte size and bit count reflect the same primitive layout.
TEST(FeatureReflection, PrimitiveWidth) {
    types::PrimitiveType t{types::TypeId{"int"}};
    t.set("size", std::size_t{4});
    CHECK(t.bits == 32);
    t.set("bits", std::size_t{9});
    CHECK(std::any_cast<std::size_t>(t.get("size")) == 2);
    t.set("signedness", types::PrimitiveSignedness::Signed);
    CHECK(t.signedness == types::PrimitiveSignedness::Signed);
    CHECK(fails<std::invalid_argument>([&] { t.set("size", std::numeric_limits<std::size_t>::max()); }));
    CHECK(fails<std::invalid_argument>([&] { t.set("bits", std::size_t{}); }));
    CHECK(fails<std::invalid_argument>([&] { t.set("alignmentBits", std::size_t{}); }));
    CHECK(t.bits == 9);
}

/// @brief A frozen type cannot be changed through the base interface.
TEST(FeatureReflection, CannotWriteFrozenType) {
    types::PrimitiveType t{types::TypeId{"int"}};
    t.set("bits", std::size_t{32});
    t.freeze();
    qilarium::reflection::Reflectable &view{t};
    CHECK(std::any_cast<bool>(view.get("frozen")));
    CHECK(fails<std::logic_error>([&] { view.set("size", std::size_t{8}); }));
    CHECK(t.bits == 32);
}

/// @brief A frozen struct's composition is read-only and returned by value.
TEST(FeatureReflection, StructComposition) {
    types::aggregate::StructType point{types::TypeId{"Point"}};
    const auto fields{std::any_cast<std::vector<types::TypeComponent>>(point.get("fields"))};
    CHECK(fields.empty());
    point.set("fields", std::vector<types::TypeComponent>{{"x", types::TypeId{"int"}, {}}});
    CHECK(point.fields().size() == 1);
    point.freeze();
    CHECK(fails<std::logic_error>([&] { point.set("fields", fields); }));
}

/// @brief Built-in descriptor names are reserved even during construction.
TEST(FeatureReflection, RejectsShadowedMetadata) {
    struct Invalid : EngineFeature {
        /// @brief Intentionally declares a conflicting key.
        Invalid() : EngineFeature{"invalid"} {
            property("version", 1);
        }
    };

    CHECK(fails<std::invalid_argument>([] { Invalid f{}; }));
}

/// @brief Metadata may depend on a setting without recursively visiting info().
TEST(FeatureReflection, MetadataCanReadOwnedSettings) {
    namespace essentials = qilarium::assets::essentials;

    struct Custom final : essentials::EssentialFeature {
        mutable int calls{};

        /// @brief Adds a user-defined option to an Essentials feature.
        Custom() {
            property("enabled", true);
        }

        /// @brief Computes the description from the current option.
        essentials::EssentialInfo info() const override {
            ++calls;
            essentials::EssentialInfo data{};
            data.description = std::any_cast<bool>(get("enabled")) ? "on" : "off";
            return data;
        }

        /// @brief This fixture has no registration side effects.
        void install(essentials::EssentialsController &) const override {}
    } f{};

    CHECK(f.get().back() == "enabled");
    f.set("enabled", false);
    CHECK(f.calls == 0);
    CHECK(std::any_cast<std::string>(f.get("description")) == "off");
    CHECK(f.calls == 1);
}

/// @brief Field assignment, metadata assignment and descriptor replacement cannot bypass freeze.
TEST(FeatureReflection, CppViewsAreReadOnly) {
    using Primitive = types::PrimitiveType;
    using Struct = types::aggregate::StructType;
    static_assert(!std::is_assignable_v<decltype((std::declval<Primitive &>().bits)), std::size_t>);
    static_assert(!std::is_assignable_v<decltype((std::declval<Primitive &>().alignmentBits)), std::size_t>);
    static_assert(
        !std::is_assignable_v<decltype((std::declval<Primitive &>().signedness)), types::PrimitiveSignedness>);
    static_assert(!std::is_assignable_v<decltype((std::declval<Primitive &>().representation)), std::nullptr_t>);
    static_assert(!std::is_assignable_v<decltype((std::declval<Primitive &>().id)), types::TypeId>);
    static_assert(!std::is_assignable_v<decltype((std::declval<Primitive &>().extensions)), types::ExtensionSet>);
    static_assert(!std::is_assignable_v<decltype((std::declval<Struct &>().capabilities)), types::TypeCapabilities>);
    static_assert(!std::is_copy_assignable_v<Primitive> && !std::is_move_assignable_v<Struct>);
    Primitive t{types::TypeId{"i32"}};
    t.setBits(32);
    t.setAlignmentBits(8);
    t.setSignedness(types::PrimitiveSignedness::Signed);
    t.addExtension<int>(42);
    t.freeze();
    CHECK(fails<std::logic_error>([&] { t.setBits(5); }));
    CHECK(fails<std::logic_error>([&] { t.setAlignmentBits(16); }));
    CHECK(fails<std::logic_error>([&] { t.setSignedness(types::PrimitiveSignedness::Unsigned); }));
    CHECK(fails<std::logic_error>([&] { t.setRepresentation(std::make_shared<types::OpaqueRepresentation>()); }));
    CHECK(fails<std::logic_error>([&] { t.addExtension<int>(8); }));
    CHECK(*t.extensions.get<int>() == 42);
    CHECK(t.bits == 32 && t.alignmentBits == 8);
}

/// @brief Copying or moving a descriptor never leaves its public views bound to the source.
TEST(FeatureReflection, CopiesPreserveAndRebindTypeViews) {
    const auto copy{[] {
        types::PrimitiveType original{types::TypeId{"num"}};
        original.setSize(2);
        original.addExtension<int>(3);
        auto draft{original};
        draft.setBits(24);
        draft.addExtension<int>(4);
        CHECK(original.bits == 16);
        CHECK(*original.extensions.get<int>() == 3);
        draft.freeze();
        types::PrimitiveType result{std::move(draft)};
        CHECK(draft.frozen() && draft.bits == 24 && draft.representation);
        return result;
    }()};
    CHECK(copy.frozen() && copy.bits == 24);
    CHECK(*copy.extensions.get<int>() == 4);
    CHECK(std::any_cast<std::size_t>(copy.get("size")) == 3);
}

/// @brief Shape metadata is typed and immutable after publication.
TEST(FeatureReflection, PrimitiveRepresentation) {
    using Representation = std::shared_ptr<const types::PrimitiveRepresentation>;
    types::PrimitiveType t{types::TypeId{"word"}};
    t.set("representation", Representation{std::make_shared<const types::IntegerRepresentation>()});
    auto rep{std::any_cast<Representation>(t.get("representation"))};
    CHECK(dynamic_cast<const types::IntegerRepresentation *>(rep.get()) != nullptr);
    CHECK(fails<std::invalid_argument>([&] { t.set("representation", Representation{}); }));
    CHECK(t.representation == rep);
    t.freeze();
    CHECK(fails<std::logic_error>([&] { t.set("representation", rep); }));
}

/// @brief Field replacement is validated as a whole and readbacks are copies.
TEST(FeatureReflection, RejectsInvalidFieldListsAtomically) {
    using Fields = std::vector<types::TypeComponent>;
    types::aggregate::StructType point{types::TypeId{"Point"}};
    const types::TypeId integer{"int"};
    point.set("fields", Fields{{"x", integer, {}}});
    CHECK(fails<std::invalid_argument>([&] { point.set("fields", Fields{{"y", integer, {}}, {"y", integer, {}}}); }));
    CHECK(fails<std::invalid_argument>([&] { point.set("fields", Fields{{"", integer, {}}}); }));
    CHECK(fails<std::invalid_argument>([&] { point.set("fields", Fields{{"y", {}, {}}}); }));
    auto copy{std::any_cast<Fields>(point.get("fields"))};
    copy[0].name = "other";
    CHECK(point.fields().size() == 1 && point.fields()[0].name == "x");
    point.freeze();
    CHECK(point.fields()[0].extensions.frozen());
    CHECK(fails<std::logic_error>([&] { point.setFields(copy); }));
    auto moved{std::move(point)};
    CHECK(point.fields().size() == 1 && moved.frozen());
}

/// @brief Registry checks apply to reflected structures as well as builder fields.
TEST(FeatureReflection, ResolvesFieldsAndComputesActualLayout) {
    types::TypeController types{};
    types.definePrimitive("u16").bits(16).alignmentBits(16).commit();
    types.registerAlias("word", types::TypeId{"u16"});
    auto builder{types::aggregate::defineStruct(types, "Pair")};
    builder.definition().set(
        "fields", std::vector<types::TypeComponent>{{"a", types::TypeId{"word"}, {}}, {"b", types::TypeId{"u16"}, {}}});
    builder.commit();
    const auto &pair{dynamic_cast<const types::aggregate::StructType &>(types.requireType(types::TypeId{"Pair"}))};
    CHECK(pair.fields()[0].type == types::TypeId{"u16"});
    CHECK(pair.fields()[0].extensions.frozen());
    types::LayoutController layouts{types};
    CHECK(layouts.compute(types::TypeId{"Pair"}).bitSize == 32);
}

/// @brief Registration cannot bypass layout or reference validation.
TEST(FeatureReflection, RejectsUnknownComponentAndZeroWidth) {
    types::TypeController registry{};
    auto bad{std::make_unique<types::aggregate::StructType>(types::TypeId{"Bad"})};
    bad->setFields({{"x", types::TypeId{"Missing"}, {}}});
    CHECK(fails<std::runtime_error>([&] { registry.registerType(std::move(bad)); }));
    CHECK(!registry.hasType(types::TypeId{"Bad"}));
    CHECK(fails<std::runtime_error>([&] {
        registry.registerType(std::make_unique<types::PrimitiveType>(types::TypeId{"Empty"}));
    }));
    CHECK(!registry.hasType(types::TypeId{"Empty"}));
}

/// @brief The selected associativity and token affect parsing, not only metadata.
TEST(FeatureReflection, OperatorPatternAndGrouping) {
    atomic::operations::SubtractOperationAtomic sub{};
    sub.set("pattern", atomic::TokenPattern::text("~"));
    sub.set("associativity", qilarium::parser::Associativity::Right);
    CHECK(fails<std::invalid_argument>([&] { sub.set("pattern", atomic::TokenPattern::text("")); }));
    CHECK(sub.info().pattern.token == "~");
    EngineController engine{};
    atomic::AtomicController atoms{engine};
    atoms.use(atomic::literals::IntegerLiteralAtomic{});
    atoms.use(sub);
    CHECK(engine.eval(*engine.parse("10 ~ 3 ~ 1")).asInt() == 8);
}

/// @brief Prefix parsing observes the configured binding power of the installed copy.
TEST(FeatureReflection, UnaryBindingPower) {
    atomic::operations::NumericNegateOperationAtomic neg{};
    neg.set("precedence", 5);
    CHECK(fails<std::logic_error>([&] { neg.set("associativity", qilarium::parser::Associativity::Left); }));
    EngineController engine{};
    atomic::AtomicController atoms{engine};
    atoms.use(atomic::literals::IntegerLiteralAtomic{});
    atoms.use(atomic::operations::AddOperationAtomic{});
    atoms.use(neg);
    neg.set("precedence", 30);
    CHECK(engine.eval(*engine.parse("-2 + 3")).asInt() == -5);
}

/// @brief Comparison and short-circuit implementations expose the same binding policy.
TEST(FeatureReflection, LogicalAndComparisonSettings) {
    atomic::operations::LogicalAndOperationAtomic logical{};
    atomic::operations::EqualOperationAtomic comparison{};
    logical.set("precedence", 12);
    comparison.set("precedence", 13);
    CHECK(logical.info().precedence == 12 && comparison.info().precedence == 13);
    CHECK(fails<std::invalid_argument>([&] { logical.set("precedence", -1); }));
    CHECK(
        fails<std::invalid_argument>([&] { comparison.set("pattern", atomic::TokenPattern::suffixed("$int", "s")); }));
}

/// @brief Both boolean keywords can be swapped with a single validated write.
TEST(FeatureReflection, BooleanKeywords) {
    using Tokens = atomic::literals::BooleanLiteralTokens;
    atomic::literals::BooleanLiteralAtomic flag{};
    flag.set("tokens", Tokens{"oui", "non"});
    CHECK(fails<std::invalid_argument>([&] { flag.set("tokens", Tokens{"same", "same"}); }));
    flag.set("pattern", atomic::TokenPattern::keywordText("vrai"));
    EngineController engine{};
    atomic::AtomicController atoms{engine};
    atoms.use(flag);
    CHECK(engine.eval(*engine.parse("vrai")).truthy());
    CHECK(!engine.eval(*engine.parse("non")).truthy());
}

/// @brief A rejected suffix expression leaves the previous binding intact.
TEST(FeatureReflection, LiteralSuffixValidation) {
    atomic::literals::IntegerLiteralAtomic literal{};
    literal.set("pattern", atomic::TokenPattern::suffixed("$int", "u"));
    CHECK(fails<std::runtime_error>([&] { literal.set("pattern", atomic::TokenPattern::suffixRegex("$int", "[")); }));
    CHECK(literal.info().pattern.suffix == "u");
}

/// @brief A source vector kept alive by the caller cannot alias a published field.
TEST(FeatureReflection, OwnedCompositionSnapshot) {
    types::aggregate::StructType definition{types::TypeId{"Pair"}};
    std::vector<types::TypeComponent> fields{{"left", types::TypeId{"i32"}, {}}};
    definition.setFields(std::move(fields));
    definition.freeze();
    CHECK(fields.size() == 1);
    if (!fields.empty()) {
        fields[0].name = "changed";
    }
    CHECK(definition.fields()[0].name == "left");
}

/// @brief A shared pointer to a built-in representation cannot reopen a frozen layout.
TEST(FeatureReflection, RepresentationIsImmutableEvenThroughOriginalHandle) {
    static_assert(!std::is_assignable_v<
                  decltype((std::declval<types::IntegerRepresentation &>().encoding)),
                  types::IntegerEncoding>);
    static_assert(!std::is_assignable_v<
                  decltype((std::declval<types::FloatingPointRepresentation &>().exponentBits)),
                  std::size_t>);
    static_assert(
        !std::
            is_assignable_v<decltype((std::declval<types::FixedPointRepresentation &>().fractionalBits)), std::size_t>);
    auto format{std::make_shared<types::IntegerRepresentation>(types::IntegerEncoding::PureBinary)};
    types::PrimitiveType value{types::TypeId{"u32"}};
    value.setBits(32);
    value.setRepresentation(format);
    value.freeze();
    CHECK(value.representation == format);
}

/// @brief Each descriptor edit breaks revision sharing, while failed writes do not.
TEST(FeatureReflection, RevisionTracksBuiltinAndCustomWrites) {
    IntegerFeature f{};
    auto first{f.identity()};
    f.set("description", std::string{"integer"});
    auto second{f.identity()};
    CHECK(first != second);
    f.set("version", std::string{"1"});
    auto third{f.identity()};
    CHECK(second != third);
    CHECK(fails<std::runtime_error>([&] { f.set("version", std::string{}); }));
    CHECK(f.identity() == third);
    f.set("size", std::size_t{16});
    CHECK(f.identity() != third);
}
