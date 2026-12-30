/**
 * @file ControlFlow.hpp
 * @brief Controls whether statement() also installs the trigger in the lexer.
 *
 * Declares TriggerRegistration, StatementSpec, LoopGuard.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_CONTROLFLOW_CONTROLFLOW_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_CONTROLFLOW_CONTROLFLOW_HPP

#include "../EngineController.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace qilarium::controlflow {

/**
 * @enum TriggerRegistration
 * @brief Controls whether statement() also installs the trigger in the lexer.
 */
enum class TriggerRegistration {
    Existing, /**< The trigger is already tokenized by another registration. */

    Keyword, /**< Register the trigger as a lexer keyword. */

    /**
     * @brief Register the trigger as a lexer symbol.
     */
    Symbol
};

/**
 * @struct StatementSpec
 * @brief Hooks composing one language-defined control-flow statement.
 *
 * The specification is converted to a regular EngineFeature installer, so
 * custom control flow participates in the same transactional installation as
 * every other Qilarium language feature.
 */
struct StatementSpec {
    ids::ParseDomain domain{ids::ParseDomain{""}}; /**< Parser domain receiving the statement rule. */

    std::string trigger{}; /**< Parser-rule key and optional lexer trigger text. */

    TriggerRegistration triggerRegistration{TriggerRegistration::Existing}; /**< Whether the trigger is existing, a keyword, or a symbol. */

    ast::NodeSchema schema{}; /**< AST schema registered for the statement node. */

    parser::ParseFn parse{}; /**< Parser callback constructing the statement node. */

    std::optional<runtime::StmtHandler> runtime{}; /**< Optional runtime statement handler. */
};

/**
 * @brief Builds an EngineFeature installer from a control-flow statement spec.
 *
 * The returned installer performs the requested lexer registration, then
 * installs the AST schema, parser rule, optional runtime handler, and optional runtime handler. Use it with EngineFeature::onInstall() so the complete statement
 * participates in normal transactional feature installation.
 *
 * @param spec Statement registrations to compose.
 * @return Installer suitable for EngineFeature::onInstall().
 * @throws std::runtime_error If the domain, trigger, schema kind, or parser
 * callback is missing.
 */
controllers::EngineFeature::Installer statement(StatementSpec spec);

/**
 * @class LoopGuard
 * @brief Reusable iteration guard for language-defined loops.
 *
 * A maximum of zero means unlimited execution. Call step() immediately before
 * each body execution.
 */
class LoopGuard final {
public:
    /**
     * @brief Constructs a `LoopGuard` instance.
     *
     * @param maximumIterations Upper bound on completed loop visits.
     */
    explicit LoopGuard(std::size_t maximumIterations = 0);

    /**
     * @brief Records one loop-body execution.
     * @throws std::runtime_error If the configured maximum has already been reached.
     */
    void step();

    /**
     * @brief Returns the number of accepted body executions.
     */
    std::size_t iterations() const noexcept;

    /**
     * @brief Returns the configured maximum, where zero means unlimited.
     */
    std::size_t maximumIterations() const noexcept;

private:
    std::size_t maximumIterations_{};
    std::size_t iterations_{};
};

} // namespace qilarium::controlflow

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_CONTROLFLOW_CONTROLFLOW_HPP
