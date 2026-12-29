/// @file LanguageAccessFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumReflection, ForkAndMergeLanguageHandles) {
    Session s{};
    s.run(R"(
        Language a=language.current().fork();
        Language b=language.current().fork();
        a.types.int.size=8;
        b.types.int.size=16;
        Language c=merge(a,b);
    )");
    CHECK_EQ(s.vm->version(), 0u);
    CHECK_EQ(s.run("c.types.int.size;").asInt(), 16);
    CHECK_EQ(s.run("a.types.int.size;").asInt(), 8);
    CHECK_EQ(s.run("language.activate(c); sizeof(int);").asInt(), 16);
    CHECK_EQ(s.run("V0::type::int.size;").asInt(), 4);
}

TEST(LanguageAccessFeature, CurrentVersionAtBoot) {
    programs::integer(R"(language.current().version;)", 0);
}

TEST(LanguageAccessFeature, IndependentHead) {
    programs::integer(R"(Language child=language.fork();child.types.int.size=8;language.version;)", 0);
}

TEST(LanguageAccessFeature, ActivationSelectsFork) {
    programs::integer(
        R"(Language child=language.fork();child.types.int.size=8;language.activate(child);sizeof(int);)", 8);
}

TEST(LanguageAccessFeature, NewestEditWinsMerge) {
    programs::integer(
        R"(Language a=fork();Language b=fork();b.types.int.size=8;a.types.int.size=6;merge(a,b).types.int.size;)", 6);
}

TEST(LanguageAccessFeature, UnknownVersion) {
    programs::rejects(R"(language.at(12345);)", "Unknown version");
}
