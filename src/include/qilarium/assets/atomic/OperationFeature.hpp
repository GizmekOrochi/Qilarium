/**
 * @file OperationFeature.hpp
 * @brief Describes the operand structure of an operation.
 *
 * Declares OperationArity, OperationInfo, OperationFeature, ConfigurableOperation.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_OPERATIONFEATURE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_OPERATIONFEATURE_HPP

#include "qilarium/engine/foundation/Reflectable.hpp"

#include "qilarium/assets/atomic/AtomicPattern.hpp"
#include "qilarium/engine/EngineController.hpp"

#include <string>
#include <vector>

namespace qilarium::assets::atomic {

/**
 * @enum OperationArity
 * @brief Describes the operand structure of an operation.
 *
 * The arity determines how the operation is parsed and where its operand or
 * operands appear relative to the operator token.
 */
enum class OperationArity {
    /**
     * @brief Operation accepts a single operand before evaluation.
     *
     * The operator appears before its operand.
     */
    Unary,

    /**
     * @brief Operation accepts two operands.
     *
     * One operand appears on each side of the operator.
     */
    Binary,

    /**
     * @brief Operation accepts a single operand and appears after it.
     *
     * The operator is parsed after the expression it applies to.
     */
    Postfix
};

/**
 * @struct OperationInfo
 * @brief Describes an operation feature available to an atomic controller.
 *
 * OperationInfo contains the metadata required to identify, register and
 * document an operation implementation.
 *
 * It describes how the operator is recognized, how it participates in Pratt
 * parsing, and which capabilities it provides or requires.
 */
struct OperationInfo {
    std::string id{}; /**< Unique identifier of the operation. */

    std::string version{"0.1.0"}; /**< Operation version. */

    std::string description{}; /**< Human-readable description of the operation. */

    /**
     * @brief Operand structure of the operation.
     *
     * This determines whether the operation is registered as a unary, binary,
     * or postfix parser rule.
     */
    OperationArity arity{OperationArity::Binary};

    /**
     * @brief Token pattern used to recognize the operation.
     *
     * The pattern determines how the parser binding identifies the operator.
     */
    TokenPattern pattern{};

    /**
     * @brief Parser precedence assigned to the operation.
     *
     * Precedence controls how strongly the operator binds relative to other
     * registered operations.
     */
    int precedence{};

    /**
     * @brief Associativity used when parsing chained operations.
     *
     * This mainly affects binary operators with the same precedence.
     */
    parser::Associativity associativity{parser::Associativity::Left};

    /**
     * @brief Capabilities provided by this operation.
     *
     * These capabilities can satisfy dependencies declared by other atomic
     * features.
     */
    std::vector<std::string> capabilities{};

    /**
     * @brief Capabilities required before this operation can be used.
     *
     * Installation can use this list to ensure required functionality is
     * already available.
     */
    std::vector<std::string> requiredCapabilities{};
};

class AtomicController;

/**
 * @class OperationFeature
 * @brief Base interface for operation feature implementations.
 *
 * OperationFeature defines the common contract used by atomic operator modules.
 * Each implementation exposes its metadata through info() and installs the
 * parser and runtime behavior required by the operation through install().
 *
 * Implementations are installed through an AtomicController and are not owned
 * by the controller.
 */
class OperationFeature : public reflection::Reflectable {
public:
    /**
     * @brief Virtual destructor.
     *
     * Allows derived operation implementations to be destroyed safely through
     * an OperationFeature pointer or reference.
     */
    virtual ~OperationFeature();

    /**
     * @brief Returns metadata describing the operation feature.
     *
     * The returned structure defines the operator pattern, arity, precedence,
     * associativity and capability requirements.
     *
     * @return Operation registration and capability information.
     */
    virtual OperationInfo info() const = 0;

    /**
     * @brief Installs the operation feature into an atomic controller.
     *
     * Implementations use the controller to register the parser bindings, AST
     * construction behavior and runtime evaluation logic required by the
     * operation.
     *
     * @param controller Controller receiving the operation registration.
     */
    virtual void install(AtomicController &controller) const = 0;

protected:
    /**
     * @brief Describes the properties available through get() and set().
     */
    void reflect(Properties &property) const override;

    /**
     * @brief Fixed features keep their token binding read-only.
     */
    virtual void setPattern(const TokenPattern &) {
        throw std::logic_error("Read-only property 'pattern'");
    }

    /**
     * @brief Fixed features keep their grouping policy read-only.
     */
    virtual void setAssociativity(parser::Associativity) {
        throw std::logic_error("Read-only property 'associativity'");
    }

    /**
     * @brief Override only when precedence is a configurable part of this feature.
     */
    virtual void setPrecedence(int) {
        throw std::logic_error("Read-only property 'precedence'");
    }
};

/**
 * @class ConfigurableOperation
 * @brief Shared syntax for built-in operations whose parser bindings are configurable.
 *
 * The settings are consumed at installation. An installed parser owns its copy.
 */
class ConfigurableOperation : public OperationFeature {
protected:
    /**
     * @brief Initializes a pattern, binding power and grouping policy.
     */
    ConfigurableOperation(TokenPattern pattern, int precedence, parser::Associativity associativity);
    TokenPattern pattern_{};
    int precedence_{};
    parser::Associativity associativity_{};

private:
    /**
     * @brief Accepts token text or a parser key. Infix rules do not consume suffixes.
     */
    void setPattern(const TokenPattern &pattern) override;

    /**
     * @brief Rejects binding powers outside the parser's supported range.
     */
    void setPrecedence(int precedence) override;

    /**
     * @brief Changes grouping for binary operators only.
     */
    void setAssociativity(parser::Associativity value) override;
};

} // namespace qilarium::assets::atomic

#endif // QILARIUM_PUBLIC_QILARIUM_ASSETS_ATOMIC_OPERATIONFEATURE_HPP
