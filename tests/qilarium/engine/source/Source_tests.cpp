/// @file Source_tests.cpp
#include "support/Assertions.hpp"

#include <qilarium/engine/source/Source.hpp>
#include <Qilarium.hpp>

using namespace qilarium;

TEST(Source, FileLabelIsIndependentOfCanonicalId) {
    controllers::EngineController e{};
    auto tokens{e.tokenizeSource({"memory:/id", "label.qlm", "value"})};
    CHECK_EQ(tokens[0].span.begin.file, "label.qlm");
    CHECK_EQ(tokens[0].span.end.offset, 5u);
}

TEST(Source, EmptySourceRetainsTerminalLocation) {
    controllers::EngineController e{};
    auto tokens{e.tokenizeSource({"empty", "blank.qlm", ""})};
    CHECK_EQ(tokens.size(), 1u);
    CHECK(tokens.front().kind == token::Kind::End);
    CHECK_EQ(tokens.front().span.begin.offset, 0u);
}

TEST(Source, ResolverCarriesImporterIdentity) {
    controllers::EngineController e{};
    e.sources().resolver("virtual", [](const source::SourceRequest &q) {
        return source::Source{q.importer + "/" + q.specifier, "", "body"};
    });
    auto file{e.sources().resolve({"math", "root"})};
    CHECK_EQ(file.id, "root/math");
    CHECK_EQ(file.name, file.id);
}
