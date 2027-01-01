#include <commands/string_commands.hpp>
#include <algorithm>
#include <types/result.hpp>
#include <types/db_value.hpp>
#include <database/item.hpp>
#include <database/database.hpp>

#include <utility>
#include <variant>
#include <cstdint>
#include <cstddef>
#include <string>

Result SetHandler::Handle(const SetCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& value = message.value;

    RedisItem item(Value{StringValue{value}});
    const size_t new_usage = DataBase::ItemMemoryUsage(key, item);
    const RedisItem* old_item = database.FindItem(key);
    const size_t old_usage = old_item == nullptr ? 0 : DataBase::ItemMemoryUsage(key, *old_item);
    if (new_usage > old_usage && database.PossibleToAdd(new_usage - old_usage)) {
        return DataBase::OomError();
    }

    database.Store(key, std::move(item));
    return Result::Done();
}

Result GetHandler::Handle(const GetQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    auto target = database.ReadItem(key);
    if (!target) return Result::Nil();

    const auto* value = std::get_if<StringValue>(&target->value);
    if (value == nullptr) return DataBase::WrongTypeError();

    return Result::String(value->data);
}

Result StrLenHandler::Handle(const StrLenQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    auto item = database.ReadItem(key);
    if (item == nullptr) return Result::Integer(0);

    const auto* value = std::get_if<StringValue>(&item->value);
    if (value == nullptr) return DataBase::WrongTypeError();

    return Result::Integer(static_cast<int64_t>(value->data.size()));
}

Result AppendHandler::Handle(const AppendCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& value = message.value;

    RedisItem* item = database.FindItem(key);
    if (item != nullptr && std::get_if<StringValue>(&item->value) == nullptr) {
        return DataBase::WrongTypeError();
    }

    if (database.PossibleToAdd(value.size())) return DataBase::OomError();

    StringValue* string_value = database.GetOrCreateValue<StringValue>(key);
    string_value->data.append(value);
    return Result::Integer(static_cast<int64_t>(string_value->data.size()));
}
