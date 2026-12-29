/// @file Language.hpp
/// @brief Provides the public entry point for a language and its interpreters.
#pragma once

#include "standard/StandardLanguage.hpp"
#include "definition/LanguageBuilder.hpp"
#include "interpretation/Interpreter.hpp"
#include "reflection/LanguageReflection.hpp"

namespace qilarium::language {

/// Provides the public entry point for a language and its interpreters.
class Language {
public:
    /// Validate and prepare the initial definition at V0.
    explicit Language(LanguageDefinition definition);

    /// Access the history shared with sibling branches.
    VersionHistory &history() noexcept;

    /// Return the revision used by new interpreters.
    VersionId head() const noexcept;

    /// Select an existing revision without modifying running interpreters.
    void activate(VersionId version);

    /// Copy the branch head and share its immutable history.
    Language fork() const;

    /// Create an isolated program whose history outlives this facade.
    std::unique_ptr<Interpreter> interpreter();

private:
    std::shared_ptr<VersionHistory> history_{};
    VersionId head_{};
};

} // namespace qilarium::language
