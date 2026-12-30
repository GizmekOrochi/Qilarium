/**
 * @file Language.hpp
 * @brief Provides the public entry point for a language and its interpreters.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_LANGUAGE_LANGUAGE_HPP
#define QILARIUM_PUBLIC_QILARIUM_LANGUAGE_LANGUAGE_HPP

#include "standard/StandardLanguage.hpp"
#include "definition/LanguageBuilder.hpp"
#include "interpretation/Interpreter.hpp"
#include "reflection/LanguageReflection.hpp"

namespace qilarium::language {

/**
 * @class Language
 * @brief Provides the public entry point for a language and its interpreters.
 *
 * @code{.cpp}
 * qilarium::language::Language language{qilarium::language::standardLanguage()};
 * auto branch = language.fork();
 * auto session = branch.interpreter();
 * @endcode
 */
class Language {
public:
    /**
     * @brief Validate and prepare the initial definition at V0.
     *
     * @param[in] definition Initial feature set to validate and publish at the root revision.
     */
    explicit Language(LanguageDefinition definition);

    /**
     * @brief Access the history shared with sibling branches.
     *
     * @return Mutable history shared by this facade, its forks and their interpreters.
     */
    VersionHistory &history() noexcept;

    /**
     * @brief Return the revision used by new interpreters.
     *
     * @return Branch-local revision selected for the next interpreter.
     */
    VersionId head() const noexcept;

    /**
     * @brief Select an existing revision without modifying running interpreters.
     *
     * @param[in] version Previously published revision in this history.
     * @throws std::out_of_range If the revision is unknown. The previous head survives the failed lookup.
     */
    void activate(VersionId version);

    /**
     * @brief Copy the branch head and share its immutable history.
     *
     * @return A facade with its own head pointing into the same history. Activating a revision on either facade leaves the other head in place.
     */
    Language fork() const;

    /**
     * @brief Create an isolated program whose history outlives this facade.
     *
     * @return A newly owned interpreter with fresh program state, already positioned at head(). It retains shared ownership of the history.
     */
    std::unique_ptr<Interpreter> interpreter();

private:
    std::shared_ptr<VersionHistory> history_{};
    VersionId head_{};
};

} // namespace qilarium::language

#endif // QILARIUM_PUBLIC_QILARIUM_LANGUAGE_LANGUAGE_HPP
