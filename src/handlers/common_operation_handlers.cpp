#include <commands/common_commands.hpp>
#include <algorithm>
#include <types/result.hpp>
#include <database/item.hpp>
#include <database/database.hpp>

#include <utility>
#include <variant>
#include <cstdint>
#include <regex>
#include <chrono>
#include <cstddef>
#include <string>
#include <type_traits>
#include <span>
#include <vector>

Result TypeHandler::Handle(const TypeQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) {
        return Result::SimpleString("none");
    }

    return std::visit(
        [](const auto& value) -> Result {
            using ValueType = std::remove_cvref_t<decltype(value)>;
            return Result::SimpleString(std::string(ValueType::kTypeName));
        },
        item->value
    );
}

Result ExistsHandler::Handle(const ExistsQuery& message) {
    auto& database = message.database;
    const auto& keys = message.keys;

    int64_t found_count = 0;

    for (const std::string& key : keys) {
        if (database.ReadItem(key) != nullptr) ++found_count;
    }

    return Result::Integer(found_count);
}

Result DelHandler::Handle(const DelCommand& message) {
    auto& database = message.database;
    const auto& keys = message.keys;

    int64_t removed_count = 0;

    for (const std::string& key : keys) {
        auto erased_count = database.Erase(key);
        removed_count += static_cast<int64_t>(erased_count);
    }

    return Result::Integer(removed_count);
}

Result DbSizeHandler::Handle(const DbSizeQuery& message) {
    auto& database = message.database;

    return Result::Integer(static_cast<int64_t>(std::ranges::count_if(database.Entries(), [](const auto& entry) {
        return !DataBase::IsExpired(entry.second);
    })));
}

Result FlushDbHandler::Handle(const FlushDbCommand& message) {
    auto& database = message.database;

    database.Clear();
    return Result::Done();
}

Result KeysHandler::Handle(const KeysQuery& message) {
    auto& database = message.database;
    const auto& pattern = message.pattern;

    std::regex regex_pattern(DataBase::MakeRegexPattern(pattern));

    std::vector<std::string> result;
    for (const auto& [key, item] : database.Entries()) {
        if (std::regex_match(key, regex_pattern) && !DataBase::IsExpired(item)) {
            result.push_back(key);
        }
    }

    return Result::Array(std::move(result));
}

Result ExpireHandler::Handle(const ExpireCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& seconds = message.seconds;

    RedisItem* item = database.FindItem(key);
    if (item == nullptr) return Result::Integer(0);

    if (seconds <= 0) {
        (void)database.Erase(key);
        return Result::Integer(1);
    }

    item->expired_at =
        std::chrono::steady_clock::now() + std::chrono::seconds(seconds);

    return Result::Integer(1);
}

Result TtlHandler::Handle(const TtlQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Integer(-2);

    if (!item->expired_at.has_value()) {
        return Result::Integer(-1);
    }

    auto now = std::chrono::steady_clock::now();
    if (item->expired_at.value() <= now) {
        return Result::Integer(-2);
    }

    auto remaining = std::chrono::duration_cast<std::chrono::seconds>(
        item->expired_at.value() - now
    ).count();

    return Result::Integer(static_cast<int64_t>(remaining));
}

Result MemoryUsageHandler::Handle(const MemoryUsageQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Nil();

    return Result::Integer(static_cast<int64_t>(DataBase::ItemMemoryUsage(key, *item)));
}

Result ConfigSetHandler::Handle(const ConfigSetCommand& message) {
    auto& database = message.database;
    const auto& bytes = message.bytes;

    database.SetMaxMemory(bytes);
    return Result::Done();
}

Result ConfigGetHandler::Handle(const ConfigGetQuery& message) {
    auto& database = message.database;

    return Result::Integer(static_cast<int64_t>(database.MaxMemory()));
}
