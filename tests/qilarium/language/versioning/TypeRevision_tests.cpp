/// @file TypeRevision_tests.cpp
#include "support/Language.hpp"

using namespace language_tests;

TEST(LanguageHistory, PropagateOnlyAffectedRevisionIdentities) {
    VersionHistory h{
        LanguageBuilder().add(integerFeature()).add(feature("Point", {"int"})).add(feature("Box", {"Point"})).build()};
    auto a{h.fork(0, {{"syntax", feature("syntax")}})};
    auto b{LanguageReflection(h).set(a, "int", "bits", 48)};
    CHECK(h.revision(a, "Box") == h.revision(0, "Box"));
    CHECK_EQ(h.revision(b, "Box").introducedIn, b);
    CHECK_EQ(h.revision(b, "syntax").introducedIn, a);
}

TEST(LanguageHistory, MixedFieldRevisionsCreateDistinctCompositeAtMerge) {
    auto d{
        LanguageBuilder().add(integerFeature()).add(characterFeature()).add(feature("Pair", {"int", "char"})).build()};
    VersionHistory h{d};
    LanguageReflection r{h};
    auto a{r.set(0, "int", "size", 8)};
    auto b{r.set(0, "char", "size", 2)};
    auto merged{h.merge(a, b)};
    auto later{h.fork(merged, {{"keyword", feature("keyword")}})};
    CHECK_EQ(h.revision(merged, "Pair").introducedIn, merged);
    CHECK_EQ(h.revision(later, "Pair").introducedIn, merged);
    CHECK_EQ(h.revision(merged, "char").introducedIn, b);
    CHECK_EQ(h.revision(merged, "int").introducedIn, a);
}

TEST(QilariumReflection, NoImplicitCrossVersionAdditionOrAssignment) {
    Session s{};
    s.run("int a=10; language.types.int.size=8; int b=20;");
    CHECK(s.fails("a+b;", "V0::int + V1::int"));
    CHECK(s.fails("b+a;", "V1::int + V0::int"));
    CHECK(s.fails("a=b;", "Missing direct conversion"));
    CHECK(s.fails("(int)a;", "Missing direct conversion from V0::int to V1::int"));
    CHECK_EQ(s.vm->program().typeOf("a").introducedIn, 0u);
    CHECK_EQ(s.vm->program().typeOf("b").introducedIn, 1u);
    CHECK_EQ(s.run("sizeof(a);").asInt(), 4);
    CHECK_EQ(s.run("sizeof(b);").asInt(), 8);
}
