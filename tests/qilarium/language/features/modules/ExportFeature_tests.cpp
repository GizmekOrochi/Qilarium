/// @file ExportFeature_tests.cpp
#include "support/Programs.hpp"
#include "support/Language.hpp"

using namespace language_tests;

TEST(QilariumModules, ExportsSharePrivateStateAcrossCalls) {
    Session s{};
    s.vm->addModule({"counter", "counter.qlm", R"(
        int hidden=0;
        int next(){return ++hidden;}
        export int count(){return next();}
        export const int limit=40;
    )"});
    CHECK_EQ(s.run(R"(import "counter"; import "counter"; count(); limit+count();)").asInt(), 42);
    CHECK(s.fails("hidden;", "Unknown name hidden"));
    CHECK(s.fails("next();", "Unknown function next"));
    CHECK(s.fails("limit=0;", "Cannot write to a constant"));
}

TEST(ExportFeature, LocalDeclarationRejected) {
    programs::rejects(R"(export int n=4;)", "outside module");
}

TEST(ExportFeature, LocalNameRejected) {
    programs::rejects(R"(int n;export n;)", "outside module");
}
