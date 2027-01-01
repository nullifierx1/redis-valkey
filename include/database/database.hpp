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
    /* other methods */
    void SetMaxMemory(size_t bytes);

    [[nodiscard]] const Value* ReadValue(const std::string& key) const;

    using WriteObserver = std::function<void(const std::string&)>;
    void AddWriteObserver(WriteObserver observer) {
        write_observers_.push_back(std::move(observer));
    }

    enum class WriteStatus { Written, OutOfMemory };

    [[nodiscard]] WriteStatus WriteValue(const std::string& key, Value value);

    [[nodiscard]] const RedisItem* FindItem(const std::string& key) const;
    [[nodiscard]] RedisItem* FindItem(const std::string& key);
    [[nodiscard]] size_t Erase(const std::string& key) { return data_.erase(key); }
    void Clear() { data_.clear(); }
    void Store(std::string key, RedisItem item) {
        data_.insert_or_assign(std::move(key), std::move(item));
    }
    [[nodiscard]] const RedisItem* ReadItem(const std::string& key) const;
    [[nodiscard]] const auto& Entries() const { return data_; }
    [[nodiscard]] size_t MaxMemory() const { return max_memory_; }

    friend class DataBaseTestAccess;

    static std::string PopOneValue(ListValue& list, bool from_front);
    static std::vector<std::string> PopManyValues(
        ListValue& list, size_t count, bool from_front
    );

    void EraseListIfEmpty(const std::string& key, const ListValue& list);

    template <typename T>
    T* GetOrCreateValue(const std::string& key) {
        auto it = data_.find(key);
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

    static std::string MakeRegexPattern(const std::string& pattern);
    static std::optional<size_t> NormalizeListIndex(int64_t index, size_t size);
    static bool IsExpired(const RedisItem& item);
    static size_t ItemMemoryUsage(const std::string& key, const RedisItem& item);
    static size_t ValuesMemoryUsage(std::span<const std::string> values);

    size_t UsedMemory() const;
    bool PossibleToAdd(size_t bytes) const;

    /* command execution errors */
    static Result OomError();
    static Result WrongTypeError();

private:
    mutable std::unordered_map<std::string, RedisItem> data_;
    size_t max_memory_ = 0;
    std::vector<WriteObserver> write_observers_;
};