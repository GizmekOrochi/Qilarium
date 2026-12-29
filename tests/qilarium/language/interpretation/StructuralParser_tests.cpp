/// @file StructuralParser_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

namespace {

InterpretationUnit range(std::string text) {
    auto owner{std::make_shared<const source::Source>(sourceOf(std::move(text)))};
    return {owner, 0, owner->text.size()};
}

std::vector<std::string> units(std::string input) {
    auto r{range(std::move(input))};
    std::vector<std::string> parts{};
    StructuralParser parser{};
    while (auto unit{parser.next(r)}) {
        parts.push_back(unit->source->text.substr(unit->begin, unit->end - unit->begin));
        r.begin = unit->end;
    }
    return parts;
}

} // namespace

TEST(LanguageStructure, QuotedBracesAndComments) {
    auto parts{units(R"(/* ; */ print("};\""); // }
        void f(){ char c='}'; /* } */ if(1){@;} } x();)")};
    CHECK_EQ(parts.size(), 3u);
    CHECK_EQ(parts.at(2), "x();");
}

TEST(LanguageStructure, BoundariesKeepControlTailsAndInitializers) {
    auto parts{units("for(;;){break;} if(x)if(y)f();else g();else h(); do{x++;}while(x<3); int a[]={2,3};")};
    CHECK_EQ(parts.size(), 4u);
    CHECK_EQ(parts[1], "if(x)if(y)f();else g();else h();");
    CHECK_EQ(parts[2], "do{x++;}while(x<3);");
}

TEST(LanguageStructure, CustomBoundariesAreAbsoluteAndProgress) {
    StructuralParser p{};
    auto r{range("   x|y|")};
    p.add([](const InterpretationUnit &, std::size_t start) { return start + 2; });
    auto x{p.next(r)};
    CHECK_EQ(x->begin, 3u);
    CHECK_EQ(x->end, 5u);
    r.begin = x->end;
    auto y{p.next(r)};
    CHECK_EQ(y->end, 7u);
    r.begin = 7;
    CHECK(!p.next(r));
    CHECK(throws([&] { p.add({}); }));
}

TEST(LanguageStructure, BrokenRangesAndDelimitersFail) {
    StructuralParser p{};
    CHECK(throws([&] { p.next({}); }));
    CHECK(throws([&] { units("if(1) {"); }));
    CHECK(throws([&] { units("/*"); }));
    CHECK(throws([&] { units("x = \"unterminated;"); }));
    CHECK(throws([&] { units("x = (1];"); }));
    CHECK(throws([&] { units("int n=2"); }));
    p.add([](const InterpretationUnit &, std::size_t start) { return start; });
    CHECK(throws([&] { p.next(range("a;")); }));
}
