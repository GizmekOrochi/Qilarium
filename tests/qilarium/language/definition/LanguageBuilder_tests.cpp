/// @file LanguageBuilder_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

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
