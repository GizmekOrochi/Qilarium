/**
 * @file EngineController.hpp
 * @brief Describes an installable extension for an engine controller.
 *
 * Declares EngineFeature, PreprocessMode, EngineControllerOptions, EngineController.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_ENGINECONTROLLER_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_ENGINECONTROLLER_HPP

#include "qilarium/engine/foundation/Reflectable.hpp"

#include <memory>
#include <optional>

#include "execution/Runtime.hpp"
#include "foundation/Diagnostic.hpp"
#include "foundation/Ids.hpp"
#include "foundation/registry/Registry.hpp"
#include "syntax/Lexer.hpp"
#include "syntax/Node.hpp"
#include "syntax/Parser.hpp"
#include "syntax/Grammar.hpp"
#include "syntax/Token.hpp"
#include "source/SourceController.hpp"
#include "source/PreprocessorController.hpp"

#include <any>
#include <functional>
#include <string_view>
#include <type_traits>
#include <string>
#include <unordered_set>
#include <vector>
#include <utility>

namespace qilarium::controllers {

class EngineController;

/**
 * @class EngineFeature
 * @brief Describes an installable extension for an engine controller.
 *
 * EngineFeature groups the configuration needed to add one language feature to
 * an EngineController.
 *
 * A feature can declare capabilities it provides, capabilities it requires,
 * incompatible features and one or more installer callbacks.
 *
 * Installer callbacks are executed in registration order when the feature is
 * installed.
 */
class EngineFeature : public reflection::Reflectable {
public:
    /**
     * @brief Function used to install a feature into an engine.
     */
    using Installer = std::function<void(EngineController &)>;

    /**
     * @brief Installer which can read the definition being installed, including its properties.
     */
    using ConfiguredInstaller = std::function<void(EngineController &, const EngineFeature &)>;

    /**
     * @brief Creates a feature descriptor.
     *
     * New features start with version "0.1.0" and no capabilities,
     * dependencies, conflicts or installers.
     *
     * @param name Unique feature name.
     *
     * @throws std::runtime_error If name is empty.
     */
    explicit EngineFeature(std::string name);
    EngineFeature(const EngineFeature &other);
    EngineFeature &operator=(const EngineFeature &other);

    /**
     * @brief Sets the feature version.
     *
     * @param value Version string.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If value is empty.
     */
    EngineFeature &version(std::string value);

    /**
     * @brief Sets the feature description.
     *
     * @param value Description text.
     * @return Reference to this feature for chaining.
     */
    EngineFeature &description(std::string value);

    /**
     * @brief Declares a capability provided by this feature.
     *
     * Provided capabilities become available to features installed later.
     *
     * @param capability Capability name.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If capability is empty.
     */
    EngineFeature &provides(std::string capability);

    /**
     * @brief Declares a capability required before this feature can be installed.
     *
     * Installation fails if no previously installed feature provides the
     * requested capability.
     *
     * @param capability Required capability name.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If capability is empty.
     */
    EngineFeature &requiresCapability(std::string capability);

    /**
     * @brief Declares a capability dependency.
     *
     * This is an alias for requiresCapability().
     *
     * @param capability Required capability name.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If capability is empty.
     */
    EngineFeature &dependsOn(std::string capability);

    /**
     * @brief Declares a conflicting feature.
     *
     * The feature cannot be installed while a feature with this name is
     * already installed.
     *
     * @param featureName Name of an incompatible feature.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If featureName is empty.
     */
    EngineFeature &conflictsWith(std::string featureName);

    /**
     * @brief Adds an installer callback.
     *
     * Installers usually register lexer, parser, AST or runtime
     * behavior through EngineController.
     *
     * Multiple installers are allowed and are executed in registration order.
     *
     * @param installer Callback invoked during feature installation.
     * @return Reference to this feature for chaining.
     *
     * @throws std::runtime_error If installer is empty.
     */
    EngineFeature &onInstall(Installer installer);

    /**
     * @brief Registers an installer that reads this revision without capturing this.
     * @param installer Callback receiving the destination and current definition.
     * @return This descriptor for chaining.
     */
    template <class Fn>
        requires(
            !std::is_invocable_v<Fn &, EngineController &> &&
            std::is_invocable_v<Fn &, EngineController &, const EngineFeature &>)
    EngineFeature &onInstall(Fn installer) {
        return addInstaller(std::move(installer));
    }

    /**
     * @brief Returns the feature name.
     *
     * @return Feature name.
     */
    const std::string &name() const;

    /**
     * @brief Returns the feature version.
     *
     * @return Version string.
     */
    const std::string &version() const;

    /**
     * @brief Returns the feature description.
     *
     * @return Description text.
     */
    const std::string &description() const;

    /**
     * @brief Returns capabilities provided by this feature.
     *
     * @return Provided capability names.
     */
    const std::vector<std::string> &capabilities() const;

    /**
     * @brief Returns capabilities required by this feature.
     *
     * @return Required capability names.
     */
    const std::vector<std::string> &requiredCapabilities() const;

    /**
     * @brief Returns feature names that conflict with this feature.
     *
     * @return Conflicting feature names.
     */
    const std::vector<std::string> &conflicts() const;

    /**
     * @brief Applies a feature to an engine.
     *
     * For structured contributions or dependencies, delegates to the engine's
     * transactional installFeatures operation. For legacy callback-only
     * features, invokes a snapshot of the callbacks in registration order;
     * use EngineController::install to register metadata and enforce rollback.
     *
     * @param engine Engine controller to mutate.
     */
    void install(EngineController &engine) const;
    EngineFeature &include(const EngineFeature &dependency);
    EngineFeature derived(std::string name) const;
    lexer::LexerRegistry &lexicalContributions();
    parser::Grammar &grammarContributions();

    const std::vector<std::shared_ptr<const EngineFeature>> &dependencies() const {
        return dependencies_;
    }

    /**
     * @brief Process-local revision handle. Copies share it until their definitions diverge.
     */
    std::shared_ptr<const int> identity() const;
    bool sameDefinition(const EngineFeature &other) const;

protected:
    /**
     * @brief Adds a named, owned setting to the descriptor.
     * @param name Unique key, distinct from built-in metadata.
     * @param initial Copyable initial value with the type required by set().
     * @throws std::invalid_argument if the key is empty, already used or the value is absent.
     *
     * Use values rather than references into the subclass. The engine copies
     * the base descriptor into dependencies, variants and installed definitions.
     */
    void property(std::string name, std::any initial);

    /**
     * @brief An edit separates the descriptor from its previous revision.
     */
    void changingProperty() final {
        touch();
    }

    /**
     * @brief Describes the built-in metadata shared by all feature descriptors.
     */
    void reflect(Properties &fields) const final;

private:
    friend class EngineController;

    /**
     * @brief Common registration path for both installer signatures.
     */
    EngineFeature &addInstaller(ConfiguredInstaller installer);

    void touch() {
        identity_ = std::make_shared<const int>(0);
    }

    std::string name_{};
    std::string version_{};
    std::string description_{};
    std::vector<std::string> capabilities_{};
    std::vector<std::string> requiredCapabilities_{};
    std::vector<std::string> conflicts_{};
    std::vector<ConfiguredInstaller> installers_{};
    std::vector<std::shared_ptr<const EngineFeature>> dependencies_{};
    mutable std::shared_ptr<const int> identity_{std::make_shared<const int>(0)};
    std::optional<lexer::LexerRegistry> lexical_{};
    std::optional<parser::Grammar> grammar_{};
    // Raw grammar descriptors are editable; compare an owned snapshot on revision access.
    mutable std::shared_ptr<const parser::Grammar> observedGrammar_{};
    mutable std::shared_ptr<const int> observedLexical_{};
};

/**
 * @enum PreprocessMode
 * @brief Construction options for EngineController.
 *
 * The duplicate policy is forwarded to the internal registries while
 * startDomain configures the default parser entry point.
 */
enum class PreprocessMode { Disabled, LegacyDirectives };

struct EngineControllerOptions final {
    registry::DuplicatePolicy duplicatePolicy{registry::DuplicatePolicy::Error}; /**< Duplicate handling policy shared by engine registries. */

    std::string startDomain{}; /**< Default parser domain used by parse() and parseTokens(). */
    lexer::LexerDefaults lexerDefaults{lexer::LexerDefaults::Legacy};
    lexer::SelectionPolicy selectionPolicy{lexer::SelectionPolicy::LegacyOrder};
    PreprocessMode preprocessMode{PreprocessMode::LegacyDirectives};
};

/**
 * @class EngineController
 * @brief Coordinates the configurable language engine.
 *
 * EngineController is the high-level façade used to construct and operate a
 * Qilarium language.
 *
 * It owns the lexer, AST, parser and runtime registries together with
 * the diagnostic engine and installed feature metadata.
 *
 * Most registration functions simply forward to the appropriate subsystem,
 * allowing language features to configure the complete pipeline through one
 * common interface.
 */
class EngineController final {
public:
    /**
     * @brief Creates an engine controller.
     *
     * The configured duplicate policy is applied to the AST, parser and runtime
     * registries created by the controller.
     *
     * @param options Initial controller options.
     */
    explicit EngineController(EngineControllerOptions options = {});

    EngineController(const EngineController &) = default;
    EngineController &operator=(const EngineController &other);

    EngineController(EngineController &&other) : EngineController{static_cast<const EngineController &>(other)} {}

    EngineController &operator=(EngineController &&other) {
        return operator=(static_cast<const EngineController &>(other));
    }

    /**
     * @brief Registers a lexer keyword.
     *
     * The registration is forwarded to the internal LexerRegistry.
     *
     * @param keyword Keyword text.
     * @return Registration result.
     *
     * @throws std::runtime_error If keyword is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus keyword(std::string keyword);

    /**
     * @brief Registers a lexer symbol.
     *
     * The registration is forwarded to the internal LexerRegistry.
     *
     * @param symbol Symbol text.
     * @return Registration result.
     *
     * @throws std::runtime_error If symbol is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus symbol(std::string symbol);

    /**
     * @brief Explicit idempotent declarations for tokens shared between extensions.
     * Unlike keyword()/symbol(), these methods intentionally reuse already
     * registered tokens, regardless of the duplicate registration policy.
     * They return Ignored if a matching token already exists.
     */
    registry::RegisterStatus ensureKeyword(std::string keyword);
    registry::RegisterStatus ensureSymbol(std::string symbol);

    /**
     * @brief Registers an extensible preprocessor directive.
     *
     * This is a convenience wrapper around PreprocessorController::directive()
     * and is intended for use from EngineFeature installers.
     *
     * @param name Directive name without the configured prefix.
     * @param handler Directive callback.
     * @param mode Whether the callback also runs in inactive conditional branches.
     * @return Registration result.
     */
    registry::RegisterStatus directive(
        std::string name,
        source::PreprocessorController::DirectiveHandler handler,
        source::DirectiveMode mode = source::DirectiveMode::ActiveOnly);

    /**
     * @brief Registers one named handler dispatched by #pragma.
     *
     * @param name Pragma name following ``#pragma``.
     * @param handler Callback receiving the remaining pragma arguments.
     * @return Registration result.
     */
    registry::RegisterStatus pragma(std::string name, source::PreprocessorController::PragmaHandler handler);

    /**
     * @brief Registers an AST node schema.
     *
     * The schema is stored in the internal NodeRegistry and later used during
     * AST validation.
     *
     * @param schema Node schema to register.
     * @return Registration result.
     *
     * @throws std::runtime_error If the schema is invalid or duplicate registration is rejected.
     */
    registry::RegisterStatus node(ast::NodeSchema schema);

    /**
     * @brief Forward registration to the same typed API as parser(). Each domain has
     * one result type T. Omit T for AST nodes. Keys are spellings or TokenKinds.
     * See parser::ParserRegistry for precedence and fallback semantics.
     */
    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus
    rule(parser::DomainName domain, parser::RuleKey key, parser::RuleFn<T> fn, bool epsilon = false) {
        return parser_.rule<T>(std::move(domain), std::move(key), std::move(fn), epsilon);
    }

    /**
     * @brief Compatibility alias for existing AST extensions.
     */
    registry::RegisterStatus parseRule(parser::DomainName domain, std::string key, parser::ParseFn fn) {
        return rule(std::move(domain), std::move(key), std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus fallback(parser::DomainName domain, parser::RuleFn<T> fn) {
        return parser_.fallback<T>(std::move(domain), std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus prefix(parser::DomainName domain, parser::RuleKey key, parser::RuleFn<T> fn) {
        return parser_.prefix<T>(std::move(domain), std::move(key), std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus prefixFallback(parser::DomainName domain, parser::RuleKey key, parser::RuleFn<T> fn) {
        return parser_.prefixFallback<T>(std::move(domain), std::move(key), std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus
    infix(parser::DomainName domain, parser::RuleKey op, int precedence, parser::BinaryFn<T> fn) {
        return parser_.infix<T>(std::move(domain), std::move(op), precedence, std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus infix(
        parser::DomainName domain,
        parser::RuleKey op,
        int precedence,
        parser::Associativity associativity,
        parser::BinaryFn<T> fn) {
        return parser_.infix<T>(std::move(domain), std::move(op), precedence, associativity, std::move(fn));
    }

    template <parser::DomainValue T = ast::NodePtr>
    registry::RegisterStatus
    postfix(parser::DomainName domain, parser::RuleKey op, int precedence, parser::UnaryFn<T> fn) {
        return parser_.postfix<T>(std::move(domain), std::move(op), precedence, std::move(fn));
    }

    /**
     * @brief Registers a runtime expression handler.
     *
     * The handler will be selected by AST node kind during evaluation.
     *
     * @param kind AST node kind handled as an expression.
     * @param handler Evaluation handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If arguments are invalid or duplicate registration is rejected.
     */
    registry::RegisterStatus expression(std::string kind, runtime::ExprHandler handler);

    /**
     * @brief Registers a runtime expression handler using a typed node kind.
     *
     * @param kind AST node kind handled as an expression.
     * @param handler Evaluation handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If handler is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus expression(const ids::NodeKind &kind, runtime::ExprHandler handler);

    /**
     * @brief Registers a runtime statement handler.
     *
     * @param kind AST node kind handled as a statement.
     * @param handler Execution handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If arguments are invalid or duplicate registration is rejected.
     */
    registry::RegisterStatus statement(std::string kind, runtime::StmtHandler handler);

    /**
     * @brief Registers a runtime statement handler using a typed node kind.
     *
     * @param kind AST node kind handled as a statement.
     * @param handler Execution handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If handler is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus statement(const ids::NodeKind &kind, runtime::StmtHandler handler);

    /**
     * @brief Registers a runtime declaration handler.
     *
     * @param kind AST node kind handled as a declaration.
     * @param handler Declaration handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If arguments are invalid or duplicate registration is rejected.
     */
    registry::RegisterStatus declaration(std::string kind, runtime::DeclHandler handler);

    /**
     * @brief Registers a runtime declaration handler using a typed node kind.
     *
     * @param kind AST node kind handled as a declaration.
     * @param handler Declaration handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If handler is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus declaration(const ids::NodeKind &kind, runtime::DeclHandler handler);

    /**
     * @brief Registers a runtime binary operator handler.
     *
     * Registering the first binary operator also installs the runtime binary
     * dispatcher if it has not already been installed.
     *
     * @param op Operator text.
     * @param handler Binary operator handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If arguments are invalid or duplicate registration is rejected.
     */
    registry::RegisterStatus binaryOperator(std::string op, runtime::BinaryHandler handler);

    /**
     * @brief Registers a runtime binary operator handler using a typed operation.
     *
     * @param op Operator identifier.
     * @param handler Binary operator handler.
     * @return Registration result.
     *
     * @throws std::runtime_error If handler is empty or duplicate registration is rejected.
     */
    registry::RegisterStatus binaryOperator(const ids::Operation &op, runtime::BinaryHandler handler);

    /**
     * @brief Sets the AST node kind used by the runtime binary dispatcher.
     *
     * This must be configured before the first binary operator causes the
     * dispatcher to be installed.
     *
     * @param kind Binary expression node kind.
     *
     * @throws std::runtime_error If kind is empty or the binary dispatcher has already been installed.
     */
    void setBinaryNodeKind(std::string kind);

    /**
     * @brief Creates an AST node.
     *
     * This is a convenience wrapper around ast::Node::make().
     *
     * @param kind Node kind.
     * @return Shared ownership of the created node.
     *
     * @throws std::runtime_error If kind is empty.
     */
    ast::NodePtr makeNode(std::string kind) const;

    /**
     * @brief Creates an AST node using a typed node kind.
     *
     * @param kind Node kind.
     * @return Shared ownership of the created node.
     */
    ast::NodePtr makeNode(const ids::NodeKind &kind) const;

    /**
     * @brief Tokenizes source text using the configured lexer registry.
     *
     * A temporary Lexer is created from the controller's LexerRegistry.
     *
     * @param source Source text.
     * @return Token stream terminated by an end token.
     */
    std::vector<token::Token> tokenize(const std::string &source) const;

    /**
     * @brief Preprocesses one logical source while preserving source origins.
     * @param sourceValue Root logical source. Its canonical id must be non-empty.
     * @param options Per-run preprocessing options.
     * @return Ordered source-origin fragments plus the root end location.
     */
    source::PreprocessedSource
    preprocess(const source::Source &sourceValue, source::PreprocessOptions options = {}) const;

    /**
     * @brief Preprocesses and tokenizes one logical source.
     *
     * Each fragment is tokenized from its original source location and one final
     * End token is appended at the end location of the root source.
     *
     * @param sourceValue Root logical source.
     * @param options Per-run preprocessing options.
     * @return Combined token stream terminated by one End token.
     */
    std::vector<token::Token>
    tokenizeSource(const source::Source &sourceValue, source::PreprocessOptions options = {}) const;

    /**
     * @brief Preprocesses and parses one logical source using the configured start domain.
     * @param sourceValue Root logical source.
     * @param options Per-run preprocessing options.
     * @return Parsed AST root.
     * @throws std::runtime_error If no start domain is configured or preprocessing/parsing fails.
     */
    ast::NodePtr parseSource(const source::Source &sourceValue, source::PreprocessOptions options = {}) const;

    /**
     * @brief Resolves, preprocesses and parses a root source specifier.
     *
     * The root request is sent to SourceController with an empty importer id.
     *
     * @param specifier Logical root source specifier.
     * @param options Per-run preprocessing options.
     * @return Parsed AST root.
     */
    ast::NodePtr parseSource(const std::string &specifier, source::PreprocessOptions options = {}) const;

    /**
     * @brief Parses source text using the configured start domain.
     *
     * The source is first tokenized, then parsed using startDomain().
     *
     * @param source Source text.
     * @return Parsed AST root.
     *
     * @throws std::runtime_error If no start domain is configured or parsing fails.
     */
    ast::NodePtr parse(const std::string &source) const;

    /**
     * @brief Parses source text using an explicit start domain.
     *
     * The source is tokenized and the resulting token stream is forwarded to
     * parseTokens().
     *
     * @param source Source text.
     * @param startDomain Parse start domain.
     * @return Parsed AST root.
     *
     * @throws std::runtime_error If startDomain is empty or parsing fails.
     */
    ast::NodePtr parse(const std::string &source, std::string startDomain) const;

    /**
     * @brief Parses tokens using the configured start domain.
     *
     * @param tokens Token stream.
     * @return Parsed AST root.
     *
     * @throws std::runtime_error If no start domain is configured or parsing fails.
     */
    ast::NodePtr parseTokens(std::vector<token::Token> tokens) const;

    /**
     * @brief Parses tokens using an explicit start domain.
     *
     * A temporary Parser is created from the controller's ParserRegistry and
     * the requested start domain.
     *
     * @param tokens Token stream.
     * @param startDomain Parse start domain.
     * @return Parsed AST root.
     *
     * @throws std::runtime_error If startDomain is empty or parsing fails.
     */
    ast::NodePtr parseTokens(std::vector<token::Token> tokens, std::string startDomain) const;

    /**
     * @brief Validates an AST node using the configured node registry.
     *
     * Validation is forwarded to NodeRegistry and recursively checks the AST
     * structure against registered schemas.
     *
     * @param node AST node to validate.
     *
     * @throws std::runtime_error If validation fails.
     */
    void validate(const ast::Node &node) const;

    /**
     * @brief Evaluates an AST expression.
     *
     * A temporary Runtime is created using the configured RuntimeRegistry.
     *
     * @param node AST node to evaluate.
     * @return Runtime value produced by evaluation.
     *
     * @throws std::runtime_error If no runtime handler is registered or evaluation fails.
     */
    runtime::Value eval(const ast::Node &node) const;

    /**
     * @brief Executes an AST statement.
     *
     * A temporary Runtime is created using the configured RuntimeRegistry.
     *
     * @param node AST node to execute.
     *
     * @throws std::runtime_error If no runtime handler is registered or execution fails.
     */
    void exec(const ast::Node &node) const;

    /**
     * @brief Installs a feature atomically.
     *
     * Installation first validates duplicate features, conflicts and required
     * capabilities.
     *
     * A snapshot is taken first, then installers run against this controller.
     * If an installer fails, state is restored from the snapshot. Running
     * installers against the live controller ensures that callbacks which
     * borrow the installation target never capture a short-lived candidate.
     *
     * @param feature Feature to install.
     *
     * @throws std::runtime_error If the feature is duplicate, conflicts, lacks dependencies, or installation
     * fails.
     */
    void install(const EngineFeature &feature);
    void installFeatures(const std::vector<EngineFeature> &features);
    void validateSyntax() const;
    parser::SemanticValue parseValue(const std::string &source) const;
    parser::SemanticValue parseValue(const std::string &source, std::string domain) const;
    parser::SemanticValue parseTokensValue(std::vector<token::Token> tokens) const;
    parser::SemanticValue parseTokensValue(std::vector<token::Token> tokens, std::string domain) const;
    parser::SemanticValue parseSourceValue(const source::Source &source, source::PreprocessOptions options = {}) const;
    parser::SemanticValue parseSourceValue(const std::string &specifier, source::PreprocessOptions options = {}) const;

    template <class T>
    T parseAs(const std::string &text) const {
        return parser::semanticAs<T>(parseValue(text));
    }

    template <class T>
    T parseAs(const std::string &text, std::string domain) const {
        return parser::semanticAs<T>(parseValue(text, std::move(domain)));
    }

    template <class T>
    T parseTokensAs(std::vector<token::Token> tokens) const {
        return parser::semanticAs<T>(parseTokensValue(std::move(tokens)));
    }

    template <class T>
    T parseSourceAs(const source::Source &s, source::PreprocessOptions o = {}) const {
        return parser::semanticAs<T>(parseSourceValue(s, std::move(o)));
    }

    /**
     * @brief Creates a copy of the current engine state.
     *
     * The returned controller contains copies of the registries, diagnostics,
     * start domain and installed feature metadata.
     *
     * @return Snapshot of this controller.
     */
    EngineController snapshot() const;

    /**
     * @brief Replaces this controller with a previous snapshot.
     *
     * @param snapshot Snapshot to restore.
     */
    void restore(const EngineController &snapshot);

    /**
     * @brief Checks whether a feature is installed.
     *
     * Installed feature metadata is searched by feature name.
     *
     * @param name Feature name.
     * @return True if a feature with the name is installed.
     */
    bool hasFeature(const std::string &name) const;

    /**
     * @brief Gets the immutable definition captured during installation.
     * @param name Installed feature identifier.
     * @return An owning handle that remains valid after restore().
     * @throws std::out_of_range if no such feature was installed.
     */
    [[nodiscard]] std::shared_ptr<const EngineFeature> feature(std::string_view name) const;

    /**
     * @brief Checks whether an installed feature provides a capability.
     *
     * Every installed feature is searched until the requested capability is
     * found.
     *
     * @param capability Capability name.
     * @return True if the capability is available.
     */
    bool hasCapability(const std::string &capability) const;

    /**
     * @brief Publishes a capability on this engine.
     *
     * Extension controllers use this to expose capabilities from features that do
     * not use EngineFeature directly. Registering an already available
     * capability is idempotent.
     *
     * @param capability Capability name to publish.
     * @throws std::runtime_error If capability is empty.
     */
    void registerCapability(std::string capability);

    /**
     * @brief Sets the default parser start domain.
     *
     * This domain is used by parse(source) and parseTokens(tokens).
     *
     * @param startDomain Parse start domain.
     *
     * @throws std::runtime_error If startDomain is empty.
     */
    void setStartDomain(std::string startDomain);

    /**
     * @brief Returns the default parser start domain.
     *
     * @return Current start domain.
     */
    const std::string &startDomain() const;

    /**
     * @brief Returns the diagnostic engine.
     *
     * @return Mutable diagnostic engine.
     */
    diagnostics::DiagnosticEngine &diagnostics();

    /**
     * @brief Returns the diagnostic engine.
     *
     * @return Diagnostic engine.
     */
    const diagnostics::DiagnosticEngine &diagnostics() const;

    /**
     * @brief Returns the lexer registry.
     *
     * Direct access can be used for lexer configuration not exposed by the
     * EngineController convenience functions.
     *
     * @return Mutable lexer registry.
     */
    lexer::LexerRegistry &lexer();

    /**
     * @brief Returns the lexer registry.
     *
     * @return Lexer registry.
     */
    const lexer::LexerRegistry &lexer() const;

    /**
     * @brief Returns the AST node registry.
     *
     * @return Mutable node registry.
     */
    ast::NodeRegistry &nodes();

    /**
     * @brief Returns the AST node registry.
     *
     * @return Node registry.
     */
    const ast::NodeRegistry &nodes() const;

    /**
     * @brief Returns the parser registry.
     *
     * @return Mutable parser registry.
     */
    parser::ParserRegistry &parser();

    /**
     * @brief Returns the parser registry.
     *
     * @return Parser registry.
     */
    const parser::ParserRegistry &parser() const;

    /**
     * @brief Returns the runtime registry.
     *
     * @return Mutable runtime registry.
     */
    runtime::RuntimeRegistry &runtime();

    /**
     * @brief Returns the runtime registry.
     *
     * @return Runtime registry.
     */
    const runtime::RuntimeRegistry &runtime() const;

    /**
     * @brief Returns the mutable source resolver controller.
     */
    source::SourceController &sources();

    /**
     * @brief Returns the source resolver controller.
     */
    const source::SourceController &sources() const;

    /**
     * @brief Returns the mutable source preprocessor controller.
     */
    source::PreprocessorController &preprocessor();

    /**
     * @brief Returns the source preprocessor controller.
     */
    const source::PreprocessorController &preprocessor() const;

private:
    /**
     * @struct InstalledFeature
     * @brief Stored metadata for an installed feature.
     *
     * Only information needed for capability and conflict checks is retained.
     */
    struct InstalledFeature final {
        std::string name{};
        std::string version{};
        std::vector<std::string> capabilities{};
        std::vector<std::string> conflicts{};
        std::shared_ptr<const EngineFeature> definition{};
    };

    /**
     * @brief Validates whether a feature can be installed.
     *
     * The check rejects duplicate feature names, conflicts declared in either
     * direction and missing required capabilities.
     */
    void validateFeatureInstall(const EngineFeature &feature) const;
    void ensureSyntaxIdle() const;

    /**
     * @brief Stores metadata for a successfully installed feature.
     */
    void rememberFeature(const EngineFeature &feature);

    /**
     * @brief Ensures that a default parser start domain is configured.
     *
     * @param owner Function name used in the error message.
     *
     * @throws std::runtime_error If no start domain is configured.
     */
    void requireStartDomain(const std::string &owner) const;

    PreprocessMode preprocessMode_{};
    lexer::LexerRegistry lexer_{};
    ast::NodeRegistry nodes_{};
    parser::ParserRegistry parser_{};
    runtime::RuntimeRegistry runtime_{};
    source::SourceController sources_{};
    source::PreprocessorController preprocessor_{};
    mutable diagnostics::DiagnosticEngine diagnostics_{};
    std::string startDomain_{};
    std::vector<InstalledFeature> features_{};
    std::unordered_set<std::string> capabilities_{};
};

} // namespace qilarium::controllers

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_ENGINECONTROLLER_HPP
