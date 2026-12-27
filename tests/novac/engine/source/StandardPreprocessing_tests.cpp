/// @file StandardPreprocessing_tests.cpp
#include "support/Assertions.hpp"
#include <novac/engine/source/StandardPreprocessing.hpp>
#include <NovaC.hpp>
using namespace novac;
TEST(StandardPreprocessing, DefinitionsAreLocalToOneSourceRun) {
    controllers::EngineController e;
    e.install(source::standardPreprocessing());
    e.preprocess({"a","a","#define X\n"});
    auto tokens=e.tokenizeSource({"b","b","#ifdef X\nyes\n#else\nno\n#endif\n"});
    CHECK_EQ(tokens.front().text,"no");
}
TEST(StandardPreprocessing, OptionsSeedConditionalState) {
    controllers::EngineController e;
    e.install(source::standardPreprocessing());
    source::PreprocessOptions options;
    options.defines={"FLAG"};
    auto tokens=e.tokenizeSource({"test","test","#ifdef FLAG\nyes\n#endif\n"},options);
    CHECK_EQ(tokens.front().text,"yes");
}
TEST(StandardPreprocessing, InactiveIncludeNeverCallsResolver) {
    controllers::EngineController e;
    e.install(source::standardPreprocessing());
    int calls=0;
    e.sources().resolver("count",[&](const source::SourceRequest&){++calls;return std::optional<source::Source>{};});
    e.preprocess({"test","test","#if NEVER\n#include \"missing\"\n#endif\n"});
    CHECK_EQ(calls,0);
}
TEST(StandardPreprocessing, UnterminatedConditionIsDiagnosed) {
    controllers::EngineController e;
    e.install(source::standardPreprocessing());
    CHECK(rejected([&]{e.preprocess({"test","test","#ifdef X\n"});}));
}
