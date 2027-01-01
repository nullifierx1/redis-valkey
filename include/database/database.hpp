#pragma once

#include <types/db_value.hpp>
#include <types/result.hpp>
#include <database/item.hpp>

#include <string>
#include <unordered_map>
#include <optional>
#include <span>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <functional>
#include <vector>

class DataBase {
public:
    using WriteObserver = std::function<void(const std::string&)>;

private:
    mutable std::unordered_map<std::string, RedisItem> data_;
    std::vector<WriteObserver> write_observers_;
    size_t max_memory_ = 0;

public:
    enum class WriteStatus { Written, OutOfMemory };
    enum class ExpirationPolicy { Preserve, Clear };

    // Memory configuration
    [[nodiscard]] size_t MemoryLimit() const { return max_memory_; }
    void SetMemoryLimit(size_t bytes);

    // Key lookup and enumeration
    /**
     * Look up a live record without removing expired entries.
     *
     * Expected complexity: O(1).
     *
     * @param key Key to look up.
     * @return The record, or nullptr if missing or expired.
     */
    [[nodiscard]] const RedisItem* ReadItem(const std::string& key) const;
    /**
     * Count keys that have not expired.
     *
     * Complexity: O(N) for N stored keys.
     *
     * @return The number of live keys.
     */
    [[nodiscard]] size_t CountLiveKeys() const;
    /**
     * Copy the names of all live keys.
     *
     * Complexity: O(N) for N stored keys, plus copying the returned names.
     *
     * @return The live key names in unspecified order.
     */
    [[nodiscard]] std::vector<std::string> LiveKeys() const;

    // Key modification
    /**
     * Replace a value after checking the memory limit and notify observers.
     *
     * @param key Key to write.
     * @param value Replacement value.
     * @param expiration Whether to preserve a live key expiration or clear it.
     * @return Written on success or OutOfMemory if the change exceeds the limit.
     */
    [[nodiscard]] WriteStatus WriteValue(
        const std::string& key, Value value, ExpirationPolicy expiration
    );
    /**
     * Look up a live record and remove it if expired.
     *
     * Expected complexity: O(1), plus destruction of an expired value.
     *
     * @param key Key to look up.
     * @return The live record, or nullptr if missing or expired.
     */
    [[nodiscard]] RedisItem* FindItem(const std::string& key);
    /**
     * Remove a key, including any expired record still stored for it.
     *
     * Expected complexity: O(1), plus destruction of the removed value.
     *
     * @param key Key to remove.
     * @return 1 if a live key was removed, otherwise 0.
     */
    [[nodiscard]] size_t Erase(const std::string& key);
    void Clear() { data_.clear(); }

    // Write notifications
    void AddWriteObserver(WriteObserver observer) {
        write_observers_.push_back(std::move(observer));
    }

    // List operations
    /**
     * Remove one element from a nonempty list in O(1).
     *
     * @param list Nonempty list to modify.
     * @param from_front True to pop from the front, false for the back.
     * @return The removed element.
     */
    static std::string PopOneValue(ListValue& list, bool from_front);

    /**
     * Remove up to the requested number of elements in O(N) for N removals.
     *
     * @param list List to modify.
     * @param count Maximum number of elements to remove.
     * @param from_front True to pop from the front, false for the back.
     * @return The elements in removal order.
     */
    static std::vector<std::string> PopManyValues(
        ListValue& list, size_t count, bool from_front
    );

    void EraseListIfEmpty(const std::string& key, const ListValue& list);
    static std::optional<size_t> NormalizeListIndex(int64_t index, size_t size);

    // Value initialization

    /**
     * Get the requested value type or initialize a missing or expired key.
     *
     * Expected complexity: O(1), plus destruction of an expired value.
     *
     * @tparam T Stored value type to retrieve or initialize.
     * @param key Key to look up.
     * @return The value, or nullptr if a live key has a different type.
     */
    template <typename T>
    T* GetOrCreateValue(const std::string& key) {
        auto it = data_.find(key);
    /**
     * Check the record expiration against the monotonic clock in O(1).
     *
     * @param item Record to check.
     * @return True if the expiration has been reached.
     */
        if (it != data_.end() && IsExpired(it->second)) {
            data_.erase(it);
            it = data_.end();
        }
        if (it == data_.end()) {
            RedisItem item(Value{T{}});
            it = data_.emplace(key, std::move(item)).first;
        }
        return std::get_if<T>(&it->second.value);
    }

    // Key pattern matching
    static std::string MakeRegexPattern(const std::string& pattern);

    // Memory accounting
    static size_t ItemMemoryUsage(const std::string& key, const RedisItem& item);
    static size_t ValuesMemoryUsage(std::span<const std::string> values);

    size_t UsedMemory() const;
    bool PossibleToAdd(size_t bytes) const;

    /* command execution errors */
    static Result OomError();
    static Result WrongTypeError();

private:
    /** Grants tests access to storage internals. */
    friend class DataBaseTestAccess;

    /**
     * Look up a live record and remove it if expired.
     *
     * Expected complexity: O(1), plus destruction of an expired value.
     *
     * @param key Key to look up.
     * @return The live record, or nullptr if missing or expired.
     */
    [[nodiscard]] const RedisItem* FindItem(const std::string& key) const;

    /**
     * Check the record expiration against the monotonic clock in O(1).
     *
     * @param item Record to check.
     * @return True if the expiration has been reached.
     */
    static bool IsExpired(const RedisItem& item);

};