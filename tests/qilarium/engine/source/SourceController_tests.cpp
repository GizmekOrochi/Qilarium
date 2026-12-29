#include "tester.hpp"
#include "qilarium/engine/source/SourceController.hpp"

#include <optional>
#include <string>

TEST(SourceController, ResolvesThroughOrderedCallbacks) {
    qilarium::source::SourceController sources{};
    std::string trace{};

    sources.resolver("first", [&](const qilarium::source::SourceRequest &) -> std::optional<qilarium::source::Source> {
        trace += "A";
        return std::nullopt;
    });
    sources.resolver(
        "second", [&](const qilarium::source::SourceRequest &request) -> std::optional<qilarium::source::Source> {
            trace += "B";
            return qilarium::source::Source{"id:" + request.specifier, {}, "body"};
        });

    const qilarium::source::Source source{sources.resolve({"module", "main"})};
    CHECK(trace == "AB");
    CHECK(source.id == "id:module");
    CHECK(source.name == "id:module");
    CHECK(source.text == "body");
}
