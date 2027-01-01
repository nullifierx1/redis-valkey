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

    const auto status = database.WriteValue(
        key, Value{StringValue{value}}, DataBase::ExpirationPolicy::Clear
    );
    if (status == DataBase::WriteStatus::OutOfMemory) return DataBase::OomError();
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

std::variant<SetCommand, Result> SetHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    return SetCommand{database, args[0], args[1]};
}

std::variant<GetQuery, Result> GetHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1) {
        return Result::Error("wrong number of arguments");
    }

    return GetQuery{database, args[0]};
}

std::variant<StrLenQuery, Result> StrLenHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1) {
        return Result::Error("wrong number of arguments");
    }

    return StrLenQuery{database, args[0]};
}

std::variant<AppendCommand, Result> AppendHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    return AppendCommand{database, args[0], args[1]};
}
