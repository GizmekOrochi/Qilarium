/**
 * @file Preprocessor.hpp
 * @brief Parsed source directive passed to extension handlers.
 *
 * Declares Directive, DirectiveMode.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_PREPROCESSOR_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_PREPROCESSOR_HPP

#include "Source.hpp"

#include <string>

namespace qilarium::source {

/**
 * @struct Directive
 * @brief Parsed source directive passed to extension handlers.
 */
struct Directive {
    std::string name{}; /**< Directive name without the configured prefix. */

    std::string arguments{}; /**< Trimmed directive arguments. For pragma handlers, the pragma name is removed. */

    diagnostics::SourceSpan span{}; /**< Span covering the directive from its prefix through its physical content. */

    diagnostics::SourceSpan argumentsSpan{}; /**< Span covering the dispatched argument region. */
};

/**
 * @enum DirectiveMode
 * @brief Controls whether a directive runs while its conditional branch is inactive.
 */
enum class DirectiveMode {
    ActiveOnly, /**< Run only while the current conditional branch is active. */

    /**
     * @brief Run regardless of the current conditional state.
     */
    Always
};

} // namespace qilarium::source

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_SOURCE_PREPROCESSOR_HPP
