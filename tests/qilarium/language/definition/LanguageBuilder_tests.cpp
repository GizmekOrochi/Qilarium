/// @file LanguageBuilder_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageDefinition, MaterializeSupportsBothFactorySignatures) {
    using Rules = std::shared_ptr<const PreparedLanguage>;
    using Factory = Rules (*)(VersionId, const LanguageDefinition &);
    using QualifiedFactory = Rules (*)(VersionId, const LanguageDefinition &, const QualifyType &);
    const Factory create{&LanguageBuilder::materialize};
    const QualifiedFactory createQualified{&LanguageBuilder::materialize};

    std::string bound{};
    auto f{feature("probe")};
    f.bind = [&](BuildContext &, const controllers::EngineFeature &, const QualifyType &qualify) {
        bound = qualify("int");
    };
    const auto definition{LanguageBuilder().add(f).build()};
    const auto root{create(0, definition)};
    CHECK_EQ(root->version(), 0u);
    CHECK_EQ(bound, "V0::int");
    const auto revision{createQualified(5, definition, [](std::string_view name) {
        return "V3::" + std::string(name);
    })};
    CHECK_EQ(revision->version(), 5u);
    CHECK_EQ(bound, "V3::int");
}

TEST(LanguageDefinition, MinimalLanguageDoesNotAssumeAllFeatures) {
    auto d{LanguageBuilder().add(integerLiteralFeature()).add(integerFeature()).add(arithmeticFeature()).build()};
    Language lang{std::move(d)};
    auto vm{lang.interpreter()};
    CHECK_EQ(vm->run(sourceOf("1+2*3;")).asInt(), 7);
    CHECK(throws([&] { vm->run(sourceOf("3==3;")); }));
}

TEST(LanguageDefinition, RejectDuplicateMissingAndMismatched) {
    LanguageBuilder b{};
    CHECK(throws([&] { b.add({}); }));
    b.add(integerFeature());
    CHECK(throws([&] { b.add(integerFeature()); }));
    b.remove("int");
    CHECK(b.build().features().empty());
    CHECK(throws([&] { b.remove("int"); }));
    CHECK(throws([] { LanguageDefinition bad{{{"x", feature("y")}}}; }));
    CHECK(throws([] { LanguageBuilder().add(integerLiteralFeature()).build(); }, "missing feature"));
}

TEST(LanguageDefinition, FailedInstallationIsNotPublished) {
    VersionHistory history{LanguageBuilder().build()};
    auto f{feature("bad")};
    f.install = [](BuildContext &c, const controllers::EngineFeature &) {
        c.engine().symbol("@");
        throw std::runtime_error("install failed");
    };
    CHECK(throws([&] { history.fork(0, {{"bad", f}}); }, "install failed"));
    CHECK(throws([&] { history.get(1); }));
    CHECK(!history.prepare(0)->rules().engine().hasFeature("bad"));
    CHECK_EQ(history.fork(0, {}), 1u);
}
