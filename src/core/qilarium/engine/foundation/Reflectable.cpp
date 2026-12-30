/**
 * @file Reflectable.cpp
 * @brief Ordered declarations, transparent name lookup and checked writes.
 */
#include "qilarium/engine/foundation/Reflectable.hpp"

#include <typeindex>
#include <unordered_map>

namespace qilarium::reflection {
namespace {

/**
 * @struct NameHash
 * @brief Allows non-owning string_view queries without temporary strings.
 */
struct NameHash {
    using is_transparent = void;

    /**
     * @brief Uses the same hash for an owned name and a view.
     */
    std::size_t operator()(std::string_view text) const noexcept {
        return std::hash<std::string_view>{}(text);
    }
};

/**
 * @brief Maintains deterministic declaration order independently of hash buckets.
 */
template <class Value>
struct OrderedIndex {
    std::vector<std::string> names{};
    std::unordered_map<std::string, Value, NameHash, std::equal_to<>> entries{};

    /**
     * @brief Adds a unique name and rolls back if storing the order fails.
     */
    bool insert(std::string name, Value value) {
        auto [it, added]{entries.try_emplace(name, std::move(value))};
        if (!added) {
            return false;
        }
        try {
            names.push_back(std::move(name));
        } catch (...) {
            entries.erase(it);
            throw;
        }
        return true;
    }
};

/**
 * @brief Reports a lookup failure without creating a setting.
 */
[[noreturn]] void unknown(std::string_view name) {
    throw std::out_of_range("Unknown property '" + std::string(name) + "'");
}

} // namespace

/**
 * @struct Reflectable
 * @brief Per-object, copyable storage for named values.
 */
struct Reflectable::Owned : OrderedIndex<std::any> {};

/**
 * @struct Reflectable
 * @brief Immutable accessors for the dynamic type observed during declaration.
 */
struct Reflectable::Table : OrderedIndex<std::pair<Reader, Writer>> {
    /**
     * @brief Records the dynamic type, which can change during construction.
     */
    explicit Table(const std::type_info &type) : owner{type} {}

    std::type_index owner;
};

void Reflectable::clearTable() noexcept {
    std::lock_guard lock{tableMutex_};
    table_.reset();
}

std::shared_ptr<const Reflectable::Table> Reflectable::cachedTable() const {
    std::lock_guard lock{tableMutex_};
    return table_;
}

Reflectable::Reflectable() = default;
Reflectable::~Reflectable() = default;

Reflectable::Reflectable(const Reflectable &other)
    : owned_{other.owned_ ? std::make_unique<Owned>(*other.owned_) : nullptr} {}

Reflectable::Reflectable(Reflectable &&other) noexcept : owned_{std::move(other.owned_)} {
    other.clearTable();
}

Reflectable &Reflectable::operator=(const Reflectable &other) {
    if (this != &other) {
        auto next{other.owned_ ? std::make_unique<Owned>(*other.owned_) : nullptr};
        owned_ = std::move(next);
        clearTable();
    }
    return *this;
}

Reflectable &Reflectable::operator=(Reflectable &&other) noexcept {
    if (this != &other) {
        owned_ = std::move(other.owned_);
        clearTable();
        other.clearTable();
    }
    return *this;
}

void Reflectable::swapProperties(Reflectable &other) noexcept {
    owned_.swap(other.owned_);
    clearTable();
    other.clearTable();
}

void Reflectable::Properties::add(std::string_view name, Reader read, Writer write) {
    if (name.empty()) {
        throw std::logic_error("Empty property name");
    }
    if (!table_->insert(std::string{name}, {std::move(read), std::move(write)})) {
        throw std::logic_error("Duplicate property '" + std::string(name) + "'");
    }
}

void Reflectable::Properties::deny(std::string_view name) {
    throw std::logic_error("Read-only property '" + std::string(name) + "'");
}

std::shared_ptr<const Reflectable::Table> Reflectable::table() const {
    auto current{cachedTable()};
    if (current && current->owner == typeid(*this)) {
        return current;
    }
    auto next{std::make_shared<Table>(typeid(*this))};
    Properties declarations{*next};
    reflect(declarations);
    if (owned_) {
        for (const auto &name : next->names) {
            if (owned_->entries.contains(name)) {
                throw std::logic_error("Duplicate property '" + name + "'");
            }
        }
    }
    // Only the winner publishes an index. Other readers use that same instance.
    std::lock_guard lock{tableMutex_};
    if (table_ && table_->owner == next->owner) {
        return table_;
    }
    table_ = next;
    return next;
}

bool Reflectable::declares(std::string_view name) const {
    return table()->entries.contains(name);
}

void Reflectable::property(std::string name, std::any initial) {
    checkWritable();
    if (name.empty() || !initial.has_value()) {
        throw std::invalid_argument("A property needs a name and a value");
    }
    // Never invoke a virtual declaration while a base constructor is running.
    const auto cache{cachedTable()};
    if (cache && cache->entries.contains(name)) {
        throw std::invalid_argument("Duplicate property '" + name + "'");
    }
    if (!owned_) {
        owned_ = std::make_unique<Owned>();
    }
    if (!owned_->insert(name, std::move(initial))) {
        throw std::invalid_argument("Duplicate property '" + name + "'");
    }
    try {
        changingProperty();
    } catch (...) {
        owned_->entries.erase(name);
        owned_->names.pop_back();
        throw;
    }
}

void Reflectable::evaluate(std::string_view name, std::any &value, Reflectable *target) const {
    Properties request{name, value, target};
    reflect(request);
    if (!request.matched_) {
        unknown(name);
    }
}

std::vector<std::string> Reflectable::get() const {
    const auto fields{table()};
    std::vector<std::string> names{};
    names.reserve(fields->names.size() + (owned_ ? owned_->names.size() : 0));
    names.insert(names.end(), fields->names.begin(), fields->names.end());
    if (owned_) {
        names.insert(names.end(), owned_->names.begin(), owned_->names.end());
    }
    return names;
}

std::any Reflectable::get(std::string_view name) const {
    const auto definitions{table()};
    const auto &fields{definitions->entries};
    if (owned_) {
        const auto it{owned_->entries.find(name)};
        if (it != owned_->entries.end()) {
            return it->second;
        }
    }
    const auto it{fields.find(name)};
    if (it == fields.end()) {
        unknown(name);
    }
    const auto &read{it->second.first};
    if (read) {
        return read(*this);
    }
    std::any result{};
    evaluate(name, result, nullptr);
    return result;
}

void Reflectable::set(std::string_view name, std::any value) {
    checkWritable();
    const auto definitions{table()};
    const auto &fields{definitions->entries};
    if (owned_) {
        const auto it{owned_->entries.find(name)};
        if (it != owned_->entries.end()) {
            if (it->second.type() != value.type()) {
                throw std::invalid_argument("Wrong type for property '" + std::string(name) + "'");
            }
            it->second.swap(value);
            try {
                changingProperty();
            } catch (...) {
                it->second.swap(value);
                throw;
            }
            return;
        }
    }
    const auto it{fields.find(name)};
    if (it == fields.end()) {
        unknown(name);
    }
    const auto &[read, write]{it->second};
    if (write) {
        write(*this, value);
    } else if (!read) {
        evaluate(name, value, this);
    } else {
        Properties::deny(name);
    }
    changingProperty();
}

} // namespace qilarium::reflection
