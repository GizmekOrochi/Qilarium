/**
 * @file Metadata.hpp
 * @brief Generic named metadata attached to language objects.
 *
 * Declares MetadataStore.
 */

#ifndef QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_METADATA_HPP
#define QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_METADATA_HPP

#include <any>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace qilarium::metadata {

/**
 * @class MetadataStore
 * @brief Generic named metadata attached to language objects.
 *
 * MetadataStore deliberately carries no language semantics. Extensions can
 * attach arbitrary copyable C++ values under qualified string keys while core
 * Qilarium types remain unaware of the meaning of those values.
 */
class MetadataStore final {
public:
    /**
     * @brief Store a named value and return a reference to its stored representation.
     *
     * @param key Name identifying the entry in the local table.
     * @param value Value to store or convert.
     * @return Reference to the entry after storing the new value.
     */
    template <typename T>
    T &set(std::string key, T value) {
        ensureMutable();
        if (key.empty()) {
            throw std::runtime_error("MetadataStore::set: key cannot be empty");
        }
        std::any &slot{values_[std::move(key)]};
        slot = std::move(value);
        return std::any_cast<T &>(slot);
    }

    /**
     * @brief Construct a typed entry directly in the collection.
     *
     * @param key Name identifying the entry in the local table.
     * @param args Constructor arguments forwarded to the stored implementation.
     * @return Reference to the object constructed in the collection.
     */
    template <typename T, typename... Args>
    T &emplace(std::string key, Args &&...args) {
        return set<T>(std::move(key), T(std::forward<Args>(args)...));
    }

    /**
     * @brief Test for a registered entry without retrieving it.
     *
     * @param key Name identifying the entry in the local table.
     * @return True if the requested entry is present.
     */
    bool has(const std::string &key) const noexcept {
        return values_.find(key) != values_.end();
    }

    /**
     * @brief Look up the requested type without throwing for a missing entry.
     *
     * @param key Name identifying the entry in the local table.
     * @return Pointer to the matching entry, or @c nullptr if lookup fails.
     */
    template <typename T>
    T *get(const std::string &key) noexcept {
        const auto it{values_.find(key)};
        if (it == values_.end()) {
            return nullptr;
        }
        return std::any_cast<T>(&it->second);
    }

    /**
     * @brief Look up the requested type without throwing for a missing entry.
     *
     * @param key Name identifying the entry in the local table.
     * @return Pointer to the matching entry, or @c nullptr if lookup fails.
     */
    template <typename T>
    const T *get(const std::string &key) const noexcept {
        const auto it{values_.find(key)};
        if (it == values_.end()) {
            return nullptr;
        }
        return std::any_cast<T>(&it->second);
    }

    /**
     * @brief Retrieve the required entry and report a missing or incompatible entry.
     *
     * @param key Name identifying the entry in the local table.
     */
    template <typename T>
    T &require(const std::string &key) {
        T *value{get<T>(key)};
        if (!value) {
            throw std::runtime_error("MetadataStore::require: missing or mismatched metadata '" + key + "'");
        }
        return *value;
    }

    /**
     * @brief Retrieve the required entry and report a missing or incompatible entry.
     *
     * @param key Name identifying the entry in the local table.
     */
    template <typename T>
    const T &require(const std::string &key) const {
        const T *value{get<T>(key)};
        if (!value) {
            throw std::runtime_error("MetadataStore::require: missing or mismatched metadata '" + key + "'");
        }
        return *value;
    }

    /**
     * @brief Remove an entry by its metadata key.
     *
     * @param key Name identifying the entry in the local table.
     */
    void erase(const std::string &key) {
        ensureMutable();
        values_.erase(key);
    }

    /**
     * @brief Remove all entries from the mutable collection.
     */
    void clear() {
        ensureMutable();
        values_.clear();
    }

    /**
     * @brief List names currently stored in the metadata table.
     *
     * @return The current set of entry names.
     */
    std::vector<std::string> keys() const {
        std::vector<std::string> result{};
        result.reserve(values_.size());
        for (const auto &[key, value] : values_) {
            static_cast<void>(value);
            result.push_back(key);
        }
        return result;
    }

    /**
     * @brief Count the entries currently held by the collection.
     *
     * @return Number of entries.
     */
    std::size_t size() const noexcept {
        return values_.size();
    }

    /**
     * @brief Test whether the collection or range has zero length.
     *
     * @return True if the size is zero.
     */
    bool empty() const noexcept {
        return values_.empty();
    }

    /**
     * @brief Prevent further changes to this collection.
     */
    void freeze() noexcept {
        frozen_ = true;
    }

    /**
     * @brief Check whether the collection rejects further mutation.
     *
     * @return True once changes have been disabled.
     */
    bool frozen() const noexcept {
        return frozen_;
    }

private:
    /**
     * @brief Reject an attempt to modify a frozen definition.
     */
    void ensureMutable() const {
        if (frozen_) {
            throw std::runtime_error("MetadataStore: metadata is frozen");
        }
    }

    std::unordered_map<std::string, std::any> values_{};
    bool frozen_{};
};

} // namespace qilarium::metadata

#endif // QILARIUM_PUBLIC_QILARIUM_ENGINE_FOUNDATION_METADATA_HPP
