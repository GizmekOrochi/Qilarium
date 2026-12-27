/// @file Support.hpp
/// @brief Language fixtures with independent program scopes and source identities.
#pragma once
#include "tester.hpp"
#include <novac/language/Language.hpp>
#include <novac/language/Features.hpp>
#include <novac/language/versioning/DependencyGraph.hpp>
#include <algorithm>

namespace language_tests {
using namespace novac;
using namespace novac::language;
using namespace novac::language::features;
template<class F> bool throws(F&& operation, std::string_view expected = {}) {
    try { operation(); }
    catch (const std::exception& e) { return std::string_view(e.what()).find(expected) != std::string_view::npos; }
    return false;
}
inline source::Source sourceOf(std::string text) { return {"test.nc", "test.nc", std::move(text)}; }
inline Feature feature(std::string id, std::vector<std::string> deps = {}) {
    return {std::make_shared<const controllers::EngineFeature>(std::move(id)), std::move(deps), {}};
}
struct Session {
    Language language{standardLanguage()};
    std::ostringstream output;
    std::unique_ptr<Interpreter> vm{language.interpreter()};
    Session() { vm->setOutput(output); }
    runtime::Value run(std::string code) { return vm->run(sourceOf(std::move(code))); }
    bool fails(std::string code, std::string_view why = {}) { return throws([&] { run(code); }, why); }
};
} // namespace language_tests
