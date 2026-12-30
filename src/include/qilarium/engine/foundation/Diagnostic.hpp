/**
 * @file Diagnostic.hpp
 * @brief Severity level associated with a diagnostic message.
 *
 * Declares DiagnosticSeverity, SourceLocation, SourceSpan, DiagnosticLabel, DiagnosticNote, DiagnosticFixIt.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_DIAGNOSTIC_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_DIAGNOSTIC_HPP

#include "Metadata.hpp"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <string>
#include <vector>

namespace qilarium::diagnostics {

/**
 * @enum DiagnosticSeverity
 * @brief Severity level associated with a diagnostic message.
 *
 * Severity indicates whether a diagnostic is informational, potentially
 * problematic, or represents an actual processing error.
 */
enum class DiagnosticSeverity {
    Note, /**< Informational diagnostic that does not indicate a problem. */

    Warning, /**< Non-fatal diagnostic indicating a potential issue. */

    /**
     * @brief Diagnostic indicating a source or processing error.
     */
    Error
};

/**
 * @struct SourceLocation
 * @brief Identifies a position in a source file.
 *
 * A location stores both the absolute character offset and the human-readable
 * line and column position used by diagnostics.
 */
struct SourceLocation {
    std::string file{}; /**< Logical source file name. */

    std::size_t offset{}; /**< Zero-based character offset from the beginning of the source. */

    int line{1}; /**< One-based source line. */

    int column{1}; /**< One-based source column. */
    bool operator==(const SourceLocation &) const = default;
};

/**
 * @struct SourceSpan
 * @brief Describes a half-open source range.
 *
 * The range starts at begin and extends up to, but does not include, end.
 * This is useful for associating diagnostics with complete tokens or syntax
 * regions instead of a single position.
 */
struct SourceSpan {
    SourceLocation begin{}; /**< First source position included in the range. */

    SourceLocation end{}; /**< First source position after the range. */
    bool operator==(const SourceSpan &) const = default;
};

/**
 * @struct DiagnosticLabel
 * @brief Secondary source annotation attached to a diagnostic.
 */
struct DiagnosticLabel {
    SourceSpan span{};
    std::string message{};
};

/**
 * @struct DiagnosticNote
 * @brief Additional explanatory note attached to a diagnostic.
 */
struct DiagnosticNote {
    std::string message{};
    std::optional<SourceSpan> span{};
};

/**
 * @struct DiagnosticFixIt
 * @brief Machine-applicable or advisory source replacement.
 */
struct DiagnosticFixIt {
    SourceSpan span{};
    std::string replacement{};
    std::string message{};
};

/**
 * @struct Diagnostic
 * @brief Stores one diagnostic message.
 *
 * A diagnostic contains its severity, human-readable message and an optional
 * source span describing where the issue occurred.
 */
struct Diagnostic {
    DiagnosticSeverity severity{DiagnosticSeverity::Error}; /**< Severity of the diagnostic. */

    std::string message{}; /**< Human-readable diagnostic message. */

    SourceSpan span{}; /**< Source range associated with the diagnostic, if available. */

    std::string code{}; /**< Stable extension-defined diagnostic code, for example "parse.expected". */

    std::vector<DiagnosticLabel> labels{}; /**< Secondary ranges that explain relationships involved in the issue. */

    std::vector<DiagnosticNote> notes{}; /**< Explanatory notes grouped with this diagnostic. */

    std::vector<DiagnosticFixIt> fixes{}; /**< Suggested source edits. */

    metadata::MetadataStore metadata{}; /**< Arbitrary machine-readable diagnostic metadata. */
};

/**
 * @class DiagnosticException
 * @brief Exception carrying a structured diagnostic across lexer/parser boundaries.
 */
class DiagnosticException : public std::runtime_error {
public:
    explicit DiagnosticException(Diagnostic diagnostic)
        : std::runtime_error{diagnostic.message}, diagnostic_{std::move(diagnostic)} {}

    const Diagnostic &diagnostic() const noexcept {
        return diagnostic_;
    }

private:
    Diagnostic diagnostic_{};
};

/**
 * @class DiagnosticEngine
 * @brief Collects and formats diagnostics produced by the engine.
 *
 * DiagnosticEngine stores diagnostics in the order they are reported.
 * Convenience functions are provided for errors, warnings and notes, while
 * report() can be used when a complete Diagnostic object is already available.
 *
 * Reporting a diagnostic does not throw or stop processing by itself. Callers
 * can use hasErrors() to decide whether processing should continue.
 */
class DiagnosticEngine {
public:
    /**
     * @brief Adds a diagnostic to the engine.
     *
     * The diagnostic is appended to the internal list and keeps reporting
     * order.
     *
     * @param diagnostic Diagnostic to store.
     */
    void report(Diagnostic diagnostic);

    /**
     * @brief Reports an error without source location.
     *
     * This is a convenience wrapper around report() using Error severity.
     *
     * @param message Diagnostic message.
     */
    void error(std::string message);

    /**
     * @brief Reports an error with source location.
     *
     * This is a convenience wrapper around report() using Error severity.
     *
     * @param message Diagnostic message.
     * @param span Source span associated with the diagnostic.
     */
    void error(std::string message, SourceSpan span);

    /**
     * @brief Reports a coded error with source provenance.
     */
    void error(std::string message, SourceSpan span, std::string code);

    /**
     * @brief Reports a warning without source location.
     *
     * This is a convenience wrapper around report() using Warning severity.
     *
     * @param message Diagnostic message.
     */
    void warning(std::string message);

    /**
     * @brief Reports a warning with source location.
     *
     * This is a convenience wrapper around report() using Warning severity.
     *
     * @param message Diagnostic message.
     * @param span Source span associated with the diagnostic.
     */
    void warning(std::string message, SourceSpan span);

    /**
     * @brief Reports an informational note without source location.
     *
     * This is a convenience wrapper around report() using Note severity.
     *
     * @param message Diagnostic message.
     */
    void note(std::string message);

    /**
     * @brief Reports an informational note with source location.
     *
     * This is a convenience wrapper around report() using Note severity.
     *
     * @param message Diagnostic message.
     * @param span Source span associated with the diagnostic.
     */
    void note(std::string message, SourceSpan span);

    /**
     * @brief Checks whether any stored diagnostic is an error.
     *
     * The diagnostic list is scanned until the first Error severity entry is
     * found.
     *
     * @return True if at least one error diagnostic is present.
     */
    bool hasErrors() const;

    /**
     * @brief Checks whether no diagnostics are stored.
     *
     * @return True if the diagnostic list is empty.
     */
    bool empty() const;

    /**
     * @brief Removes all stored diagnostics.
     *
     * After this call, empty() returns true and previous diagnostics are no
     * longer available through diagnostics().
     */
    void clear();

    /**
     * @brief Returns all stored diagnostics.
     *
     * Diagnostics are returned in the same order in which they were reported.
     *
     * @return Diagnostics in reporting order.
     */
    const std::vector<Diagnostic> &diagnostics() const;

    /**
     * @brief Formats all diagnostics as human-readable text.
     *
     * Each diagnostic is written on its own line. File names are emitted
     * when available, followed by one-based line and column. When a valid line and column
     * are present, the output follows the form:
     *
     * severity: file:line:column: message [optional.code]
     *
     * Otherwise only the severity and message are printed.
     *
     * @return Formatted diagnostic output.
     */
    std::string format() const;

private:
    /**
     * @brief Converts a diagnostic severity to its display name.
     *
     * @param severity Severity to convert.
     * @return "note", "warning" or "error".
     */
    static std::string severityName(DiagnosticSeverity severity);

    std::vector<Diagnostic> diagnostics_{};
};

} // namespace qilarium::diagnostics

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_DIAGNOSTIC_HPP
