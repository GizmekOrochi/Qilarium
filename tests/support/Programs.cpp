/// @file Programs.cpp
/// @brief Fresh interpreter for each case, including negative tests.
#include "Programs.hpp"
#include "Language.hpp"
namespace programs {
void integer(const char* code, std::int64_t expected) {
    language_tests::Session s;
    CHECK_EQ(s.run(code).asInt64(), expected);
}
void decimal(const char* code, double expected) {
    language_tests::Session s;
    auto value = s.run(code);
    CHECK(std::holds_alternative<double>(value.data()));
    CHECK_NEAR(value.asFloat(), expected, 1e-10);
}
void boolean(const char* code, bool expected) {
    language_tests::Session s;
    CHECK_EQ(s.run(code).asBool(), expected);
}
void text(const char* code, const char* expected) {
    language_tests::Session s;
    auto value = s.run(code);
    CHECK(std::holds_alternative<std::string>(value.data()));
    CHECK_EQ(value.toString(), expected);
}
void output(const char* code, const char* expected) {
    language_tests::Session s;
    s.run(code);
    CHECK_EQ(s.output.str(), expected);
}
void rejects(const char* code, const char* reason) {
    language_tests::Session s;
    try { s.run(code); }
    catch (const std::exception& e) {
        if (std::string_view(e.what()).find(reason) != std::string_view::npos) return;
        throw tester::Failure(std::string("Expected '") + reason + "', got " + e.what());
    }
    throw tester::Failure(std::string("Expected rejection of ") + code);
}
} // namespace programs
