// Provides the public entry point for a language and its interpreters.
#pragma once
#include "standard/StandardLanguage.hpp"
#include "interpretation/Interpreter.hpp"
#include "reflection/LanguageReflection.hpp"

namespace novac::language {
/// Provides the public entry point for a language and its interpreters.
class Language {
public:
    explicit Language(LanguageDefinition definition);
    VersionHistory& history() noexcept;
    VersionId head() const noexcept;
    void activate(VersionId version);
    Language fork() const;
    std::unique_ptr<Interpreter> interpreter();
private:
    std::shared_ptr<VersionHistory> history_;
    VersionId head_{};
};

} // namespace novac::language
