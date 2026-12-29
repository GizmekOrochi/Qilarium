/// @file Support.hpp
/// @brief Language fixtures with independent program scopes and source identities.
#pragma once

#include "tester.hpp"

#include <qilarium/language/Language.hpp>
#include <qilarium/language/Features.hpp>
#include <qilarium/language/versioning/DependencyGraph.hpp>
#include <algorithm>
#include <utility>

namespace language_tests {

using namespace qilarium;
using namespace qilarium::language;
using namespace qilarium::language::features;

template <class F>
bool throws(F &&operation, std::string_view expected = {}) {
    try {
        operation();
    } catch (const std::exception &e) {
        return std::string_view(e.what()).find(expected) != std::string_view::npos;
    }
    return false;
}

inline source::Source sourceOf(std::string text) {
    return {"test.qlm", "test.qlm", std::move(text)};
}

inline Feature feature(std::string id, std::vector<std::string> deps = {}) {
    return {std::make_shared<const controllers::EngineFeature>(std::move(id)), std::move(deps), {}};
}

struct Session {
    Language language{standardLanguage()};
    std::ostringstream output{};
    std::unique_ptr<Interpreter> vm{language.interpreter()};

    Session() {
        vm->setOutput(output);
    }

    runtime::Value run(std::string code) {
        return vm->run(sourceOf(std::move(code)));
    }

    /// Require a specific diagnostic, even when the program is expected to fail.
    bool fails(std::string code, std::string_view why) {
        if (why.empty()) {
            throw tester::Failure("Expected a non-empty diagnostic");
        }
        try {
            run(std::move(code));
        } catch (const std::exception &error) {
            if (std::string_view{error.what()}.find(why) != std::string_view::npos) {
                return true;
            }
            throw tester::Failure("Expected '" + std::string{why} + "', got '" + error.what() + "'");
        }
        return false;
    }
};

} // namespace language_tests
