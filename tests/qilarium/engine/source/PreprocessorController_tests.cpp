/// @file PreprocessorController_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/source/PreprocessorController.hpp>
#include <Qilarium.hpp>

using namespace qilarium;

TEST(PreprocessorController, RejectDuplicateDirectiveNames) {
    source::PreprocessorController p{};
    auto callback{[](const source::Directive &, source::PreprocessorContext &) {}};
    p.directive("one", callback);
    CHECK(rejected([&] { p.directive("one", callback); }, "one"));
}

TEST(PreprocessorController, HooksReceiveCorrectOwningSource) {
    controllers::EngineController engine{};
    std::string id{};
    engine.directive("probe", [&](const source::Directive &, source::PreprocessorContext &c) { id = c.source().id; });
    engine.preprocess({"owned", "file.qlm", "#probe\n"});
    CHECK_EQ(id, "owned");
}

TEST(PreprocessorController, CustomPrefixDoesNotRequireHash) {
    controllers::EngineController e{};
    bool seen{};
    e.directive("run", [&](const source::Directive &, source::PreprocessorContext &) { seen = true; });
    source::PreprocessOptions options{};
    options.directivePrefix = "@";
    e.preprocess({"test", "test", "@run\n"}, options);
    CHECK(seen);
}
