/**
 * @file Value.hpp
 * @brief Represent and access data used by AST handlers.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_VALUE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_VALUE_HPP

#include <stdexcept>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace qilarium::runtime {

class Value;

/**
 * @brief Ordered sequence of possibly heterogeneous values.
 */
using Array = std::vector<Value>;

/**
 * @brief Named object properties with unspecified iteration order.
 */
using Object = std::unordered_map<std::string, Value>;

/**
 * @class Value
 * @brief Self-contained value whose active alternative determines valid accessors.
 *
 * The value owns its strings and collections. Copying it duplicates
 * their contents. Scalar factories construct handler results directly
 * without a separate dynamic allocation.
 */
class Value {
public:
    using Data = std::variant<std::monostate, int, double, bool, std::string, Array, Object, std::int64_t>; /**< Public storage alternatives. The first represents @c void. */

    /**
     * @brief Construct the @c void value.
     */
    Value() noexcept = default;
    ~Value();
    Value(const Value &) = default;
    Value(Value &&) = default;
    Value &operator=(const Value &) = default;
    Value &operator=(Value &&) = default;

    /**
     * @brief Take ownership of an alternative, including a nested collection.
     * @param data Storage to move into this value.
     */
    explicit Value(Data data) noexcept;

    /**
     * @brief Create an integer without numeric promotion.
     * @param value Native integer.
     * @return Value readable with asInt() and asFloat().
     */
    static Value integer(int value) noexcept {
        return Value{std::in_place, value};
    }

    /**
     * @brief Keep narrow values compatible with all existing integer handlers.
     */
    static Value integer64(std::int64_t value) noexcept {
        if (value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max()) {
            return integer(static_cast<int>(value));
        }
        return Value{std::in_place, value};
    }

    /**
     * @brief Read either integer representation without a narrowing conversion.
     */
    std::int64_t asInt64() const {
        if (const auto *n{std::get_if<std::int64_t>(&data_)}) {
            return *n;
        }
        return asInt();
    }

    /**
     * @brief Non-owning access for language bindings. Invalidated by reassignment.
     */
    const Data &data() const noexcept {
        return data_;
    }

    /**
     * @brief Construct a double-precision floating value.
     * @param value Number to retain, including a non-finite value.
     * @return Value readable with asFloat().
     */
    static Value floating(double value) noexcept {
        return Value{std::in_place, value};
    }

    /**
     * @brief Preserve the boolean type of the argument.
     * @param value Logical state.
     * @return Value readable with asBool().
     */
    static Value boolean(bool value) noexcept {
        return Value{std::in_place, value};
    }

    /**
     * @brief Take ownership of string bytes without interpreting them.
     * @param value Text that may contain null bytes.
     * @return Value that owns the text.
     */
    static Value string(std::string value) noexcept {
        return Value{std::in_place, std::move(value)};
    }

    /**
     * @brief Represent an expression with no result.
     * @return Value holding @c std::monostate.
     */
    static Value voidValue() noexcept {
        return {};
    }

    /**
     * @brief Read an integer without rounding or converting booleans.
     * @return Stored integer.
     * @throws std::runtime_error If the stored alternative is incompatible with this accessor.
     */
    int asInt() const {
        if (const auto *value{std::get_if<int>(&data_)}) {
            return *value;
        }
        throw std::runtime_error("Value::asInt: value is not int");
    }

    /**
     * @brief Read either numeric representation supported by the runtime.
     * @return Stored floating number or integer promoted to @c double.
     * @throws std::runtime_error If the value is neither an integer nor a floating number.
     */
    double asFloat() const {
        if (auto *n{std::get_if<std::int64_t>(&data_)}) {
            return static_cast<double>(*n);
        }
        if (const auto *value{std::get_if<double>(&data_)}) {
            return *value;
        }
        if (const auto *value{std::get_if<int>(&data_)}) {
            return static_cast<double>(*value);
        }
        throw std::runtime_error("Value::asFloat: value is not float");
    }

    /**
     * @brief Read a boolean after checking its exact type.
     * @return Stored boolean.
     * @throws std::runtime_error If the active alternative is not @c bool.
     * @see truthy()
     */
    bool asBool() const {
        if (const auto *value{std::get_if<bool>(&data_)}) {
            return *value;
        }
        throw std::runtime_error("Value::asBool: value is not bool");
    }

    /**
     * @brief Interpret this value as a condition.
     * @return False for @c void, false, numeric zeros and the empty string.
     *         Collections, even empty ones, and floating NaNs test true.
     */
    bool truthy() const noexcept {
        if (auto *n{std::get_if<std::int64_t>(&data_)}) {
            return *n != 0;
        }
        if (const auto *value{std::get_if<bool>(&data_)}) {
            return *value;
        }
        if (const auto *value{std::get_if<int>(&data_)}) {
            return *value != 0;
        }
        if (const auto *value{std::get_if<double>(&data_)}) {
            return *value != 0.0;
        }
        if (const auto *value{std::get_if<std::string>(&data_)}) {
            return !value->empty();
        }
        return !std::holds_alternative<std::monostate>(data_);
    }

    /**
     * @brief Format the value for display in the language.
     * @return Raw string contents, decimal text from std::to_string for floating
     *         numbers and recursively formatted collections in iteration order.
     */
    std::string toString() const;

private:
    /**
     * @brief Construct the selected alternative directly without a temporary variant.
     * @tparam T Type of the scalar or string forwarded by the factory.
     * @param value Data forwarded to the storage constructor.
     */
    template <class T>
    Value(std::in_place_t, T &&value) noexcept : data_{std::forward<T>(value)} {}

    /**
     * @brief Append to the buffer shared by all nested values.
     * @param[in,out] output Prefix to which the current representation is appended.
     */
    void appendTo(std::string &output) const;

    Data data_{}; /**< Storage owned by this value. */
};

} // namespace qilarium::runtime

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_EXECUTION_VALUE_HPP
