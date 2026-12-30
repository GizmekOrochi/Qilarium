/**
 * @file Reflectable.hpp
 * @brief Indexed, ordered reflection over named settings and C++ members.
 */
#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_REFLECTABLE_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_REFLECTABLE_HPP

#include <any>
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace qilarium::reflection {

/**
 * @class Reflectable
 * @brief Lists, reads and writes explicitly declared properties.
 *
 * The index caches bindings, never values or addresses into an instance.
 * Descriptors may be read concurrently once published. As for ordinary C++
 * members, writers require exclusive access to the object.
 */
class Reflectable {
    struct Table;
    struct Owned;
    using Reader = std::function<std::any(const Reflectable &)>;
    using Writer = std::function<void(Reflectable &, std::any &)>;

public:
    /**
     * @brief Destroys the descriptor and its private settings.
     */
    virtual ~Reflectable();

    /**
     * @brief Lists declared names followed by owned names in insertion order.
     */
    [[nodiscard]] std::vector<std::string> get() const;

    /**
     * @brief Returns a copy of the value. Unknown names throw std::out_of_range.
     */
    [[nodiscard]] std::any get(std::string_view name) const;

    /**
     * @brief Writes one property and notifies the owner once after success.
     * @throws std::out_of_range for an unknown name.
     * @throws std::invalid_argument for a mismatched C++ type.
     * @throws std::logic_error for a read-only property or a sealed owner.
     * @details A domain setter may reject a value before committing its change.
     */
    void set(std::string_view name, std::any value);

protected:
    /**
     * @brief Creates a descriptor without allocating a table.
     */
    Reflectable();

    /**
     * @brief Copies owned values. Bindings are rebuilt for the destination.
     */
    Reflectable(const Reflectable &other);

    /**
     * @brief Transfers the owned settings and drops cached bindings.
     */
    Reflectable(Reflectable &&other) noexcept;

    /**
     * @brief Copies the settings with a strong exception guarantee.
     */
    Reflectable &operator=(const Reflectable &other);

    /**
     * @brief Replaces this object's settings by moving them from another draft.
     */
    Reflectable &operator=(Reflectable &&other) noexcept;

    /**
     * @brief Adds an owned setting with the exact type of its initial value.
     * @throws std::invalid_argument for empty names, missing values or duplicate keys.
     */
    void property(std::string name, std::any initial);

    /**
     * @class Properties
     * @brief Builds the declaration index without evaluating getters.
     *
     * Use a pointer to a member or bind() for constant-time indexed access.
     * The value-based helpers also accept local expressions. Those expressions
     * are re-evaluated on demand and never stored as borrowed references.
     */
    class Properties final {
    public:
        Properties(const Properties &) = delete;
        Properties &operator=(const Properties &) = delete;

        /**
         * @brief Exposes a field of the current instance. Const fields are read-only.
         */
        template <class Owner, class T>
        void operator()(std::string_view name, T Owner::*member) {
            if (!table_) {
                return;
            }
            if (!member) {
                throw std::logic_error("Null member pointer");
            }
            Writer write{};
            if constexpr (!std::is_const_v<T>) {
                write = [member](Reflectable &owner, std::any &value) {
                    auto &field{dynamic_cast<Owner &>(owner).*member};
                    field = input<T>(value);
                };
            }
            add(
                name,
                [member](const Reflectable &owner) -> std::any { return dynamic_cast<const Owner &>(owner).*member; },
                std::move(write));
        }

        /**
         * @brief Indexes stateless accessors that receive the current owner.
         * @param name Unique key in the descriptor.
         * @param getter Stateless callable receiving const Owner &.
         * @param setter Optional stateless callable receiving Owner & and the value.
         * @details Capturing callbacks belong in computed() to avoid stale references.
         */
        template <class Owner, class Getter, class Setter = std::nullptr_t>
        void bind(std::string_view name, Getter getter, Setter setter = nullptr) {
            static_assert(std::is_empty_v<Getter>, "Use an owner-based getter without captures");
            if (!table_) {
                return;
            }
            Writer write{};
            if constexpr (!std::is_same_v<Setter, std::nullptr_t>) {
                static_assert(std::is_empty_v<Setter>, "Use an owner-based setter without captures");
                using T = std::decay_t<std::invoke_result_t<Getter, const Owner &>>;
                write = [setter](Reflectable &owner, std::any &value) {
                    setter(dynamic_cast<Owner &>(owner), input<T>(value));
                };
            }
            add(
                name,
                [getter](const Reflectable &owner) -> std::any { return getter(dynamic_cast<const Owner &>(owner)); },
                std::move(write));
        }

        /**
         * @brief Reads an expression, including a temporary, in the current visit.
         */
        template <class T>
        void readOnly(std::string_view name, const T &value) {
            computed(name, [&]() -> const T & { return value; });
        }

        /**
         * @brief Exposes an expression and a validating setter for existing visitors.
         */
        template <class Owner, class T, class Setter>
        void access(std::string_view name, const T &value, Setter setter) {
            computed<Owner>(name, [&]() -> const T & { return value; }, std::move(setter));
        }

        /**
         * @brief Evaluates a local callback only while its captures are alive.
         */
        template <class Owner = Reflectable, class Getter, class Setter = std::nullptr_t>
        void computed(std::string_view name, Getter getter, Setter setter = nullptr) {
            if (table_) {
                add(name, {}, {});
                return;
            }
            if (name != key_) {
                return;
            }
            if (!target_) {
                *value_ = getter();
            } else if constexpr (std::is_same_v<Setter, std::nullptr_t>) {
                deny(name);
            } else {
                using T = std::decay_t<std::invoke_result_t<Getter &>>;
                setter(dynamic_cast<Owner &>(*target_), input<T>(*value_));
            }
            matched_ = true;
        }

    private:
        friend class Reflectable;

        /**
         * @brief Creates a declaration pass.
         */
        explicit Properties(Table &table) : table_{&table} {}

        /**
         * @brief Replays one uncached expression with a borrowed argument or result.
         */
        Properties(std::string_view key, std::any &value, Reflectable *target)
            : key_{key}, target_{target}, value_{&value} {}

        /**
         * @brief Rejects invalid keys before publishing an index.
         */
        void add(std::string_view name, Reader read, Writer write);

        /**
         * @brief Reports a read-only property.
         */
        [[noreturn]] static void deny(std::string_view name);

        /**
         * @brief Validates the exact stored C++ type before invoking a setter.
         */
        template <class T>
        static const T &input(const std::any &value) {
            if (const auto *next{std::any_cast<T>(&value)}) {
                return *next;
            }
            throw std::invalid_argument("Wrong type for reflected property");
        }

        Table *table_{};
        std::string_view key_{};
        Reflectable *target_{};
        std::any *value_{};
        bool matched_{};
    };

    /**
     * @brief Declares a stable set of names. Derived overrides call the parent first.
     * @details Declare dynamic settings with property(). Keep values in the owner.
     */
    virtual void reflect(Properties &) const {}

    /**
     * @brief Applies the owner's write policy before any mutation.
     */
    virtual void checkWritable() const {}

    /**
     * @brief Receives one notification after a successful registration or write.
     */
    virtual void changingProperty() {}

    /**
     * @brief Exchanges private settings without sharing the two owners' caches.
     */
    void swapProperties(Reflectable &other) noexcept;

    /**
     * @brief Checks whether the stable declarations already use a given name.
     */
    [[nodiscard]] bool declares(std::string_view name) const;

private:
    /**
     * @brief Builds a fully validated index on first use and publishes it atomically.
     */
    [[nodiscard]] std::shared_ptr<const Table> table() const;

    /**
     * @brief Invokes a legacy expression without caching any local captures.
     */
    void evaluate(std::string_view name, std::any &value, Reflectable *target) const;

    std::unique_ptr<Owned> owned_{};
    mutable std::mutex tableMutex_{};
    mutable std::shared_ptr<const Table> table_{};
    void clearTable() noexcept;
    std::shared_ptr<const Table> cachedTable() const;
};

} // namespace qilarium::reflection

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_REFLECTABLE_HPP
