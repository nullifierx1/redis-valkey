#include <commands/set_commands.hpp>
#include <algorithm>
#include <database/item.hpp>
#include <types/db_value.hpp>
#include <types/result.hpp>
#include <database/database.hpp>

#include <string>
#include <variant>
#include <iterator>
#include <vector>
#include <span>
#include <cstdint>
#include <utility>
#include <set>

Result SAddHandler::Handle(const SAddCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& values = message.values;

    RedisItem* item = database.FindItem(key);
    if (item != nullptr && std::get_if<SetValue>(&item->value) == nullptr) {
        return DataBase::WrongTypeError();
    }

    if (database.PossibleToAdd(DataBase::ValuesMemoryUsage(values))) return DataBase::OomError();

    SetValue* set = database.GetOrCreateValue<SetValue>(key);
    int64_t added_count = 0;
    for (const std::string& value : values) {
        if (set->data.emplace(value).second) ++added_count;
    }

    return Result::Integer(added_count);
}

Result SMembersHandler::Handle(const SMembersQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Array({});

    const auto* set = std::get_if<SetValue>(&item->value);
    if (set == nullptr) return DataBase::WrongTypeError();

    return Result::Array(std::vector<std::string>(set->data.begin(), set->data.end()));
}

Result SCardHandler::Handle(const SCardQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Integer(0);

    const auto* set = std::get_if<SetValue>(&item->value);
    if (set == nullptr) return DataBase::WrongTypeError();

    return Result::Integer(static_cast<int64_t>(set->data.size()));
}

Result SIsMemberHandler::Handle(const SIsMemberQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& member = message.member;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Integer(0);

    const auto* set = std::get_if<SetValue>(&item->value);
    if (set == nullptr) return DataBase::WrongTypeError();

    return Result::Integer(set->data.contains(member));
}

Result SRemHandler::Handle(const SRemCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& values = message.values;

    RedisItem* item = database.FindItem(key);
    if (item == nullptr) return Result::Integer(0);

    auto* set = std::get_if<SetValue>(&item->value);
    if (set == nullptr) return DataBase::WrongTypeError();

    int64_t removed_count = 0;
    for (const std::string& member : values) {
        removed_count += static_cast<int64_t>(set->data.erase(member));
    }

    if (set->data.empty()) (void)database.Erase(key);
    return Result::Integer(removed_count);
}

Result SMoveHandler::Handle(const SMoveCommand& message) {
    auto& database = message.database;
    const auto& source = message.source;
    const auto& destination = message.destination;
    const auto& member = message.member;

    RedisItem* item1 = database.FindItem(source);
    if (item1 == nullptr) return Result::Integer(0);

    auto* set1 = std::get_if<SetValue>(&item1->value);
    if (set1 == nullptr) return DataBase::WrongTypeError();

    if (!set1->data.contains(member)) {
        return Result::Integer(0);
    }

    RedisItem* item2 = database.FindItem(destination);
    auto* set2 = item2 == nullptr ? nullptr : std::get_if<SetValue>(&item2->value);
    if (item2 != nullptr && set2 == nullptr) return DataBase::WrongTypeError();

    if ((set2 == nullptr || !set2->data.contains(member)) &&
        database.PossibleToAdd(sizeof(member) + member.size())) {
        return DataBase::OomError();
    }

    if (source == destination) return Result::Integer(1);

    set2 = database.GetOrCreateValue<SetValue>(destination);
    set2->data.emplace(member);
    set1->data.erase(member);
    if (set1->data.empty()) (void)database.Erase(source);

    return Result::Integer(1);
}

Result SUnionHandler::Handle(const SUnionQuery& message) {
    auto& database = message.database;
    const auto& keys = message.keys;

    std::set<std::string> result;

    for (const auto key2 : keys) {
        auto item2 = database.ReadItem(key2);
        if (item2 == nullptr) continue;

        auto union_item = std::get_if<SetValue>(&item2->value);
        if (union_item == nullptr) return DataBase::WrongTypeError();

        result.insert(union_item->data.begin(), union_item->data.end());
    }

    return Result::Array(std::vector<std::string>(result.begin(), result.end()));
}

Result SDiffHandler::Handle(const SDiffQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& another_keys = message.another_keys;

    auto item1 = database.ReadItem(key);
    if (item1 == nullptr) return Result::Array({});

    auto* origin = std::get_if<SetValue>(&item1->value);
    if (origin == nullptr) return DataBase::WrongTypeError();

    std::set<std::string> result(origin->data.begin(), origin->data.end());

    for (const auto key2 : another_keys) {
        auto item2 = database.ReadItem(key2);
        if (item2 == nullptr) continue;

        auto subtract = std::get_if<SetValue>(&item2->value);
        if (subtract == nullptr) return DataBase::WrongTypeError();

        std::set<std::string> next_result;
        std::set_difference(
            result.begin(), result.end(),
            subtract->data.begin(), subtract->data.end(),
            std::inserter(next_result, next_result.begin())
        );
        result = std::move(next_result);
    }

    return Result::Array(std::vector<std::string>(result.begin(), result.end()));
}

Result SInterHandler::Handle(const SInterQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& another_keys = message.another_keys;

    auto item1 = database.ReadItem(key);
    if (item1 == nullptr) return Result::Array({});

    auto* origin = std::get_if<SetValue>(&item1->value);
    if (origin == nullptr) return DataBase::WrongTypeError();

    std::set<std::string> result(origin->data.begin(), origin->data.end());

    for (const auto key2 : another_keys) {
        auto item2 = database.ReadItem(key2);
        if (item2 == nullptr) return Result::Array({});

        auto inter_item = std::get_if<SetValue>(&item2->value);
        if (inter_item == nullptr) return DataBase::WrongTypeError();

        std::set<std::string> next_result;
        std::set_intersection(
            result.begin(), result.end(),
            inter_item->data.begin(), inter_item->data.end(),
            std::inserter(next_result, next_result.begin())
        );
        result = std::move(next_result);
    }

    return Result::Array(std::vector<std::string>(result.begin(), result.end()));
}

std::variant<SAddCommand, Result> SAddHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() < 2) {
        return Result::Error("wrong number of arguments");
    }

    return SAddCommand{database, args[0], args.subspan(1)};
}

std::variant<SMembersQuery, Result> SMembersHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1) {
        return Result::Error("wrong number of arguments");
    }

    return SMembersQuery{database, args[0]};
}

std::variant<SCardQuery, Result> SCardHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1) {
        return Result::Error("wrong number of arguments");
    }

    return SCardQuery{database, args[0]};
}

std::variant<SIsMemberQuery, Result> SIsMemberHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    return SIsMemberQuery{database, args[0], args[1]};
}

std::variant<SRemCommand, Result> SRemHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() < 2) {
        return Result::Error("wrong number of arguments");
    }

    return SRemCommand{database, args[0], args.subspan(1)};
}

std::variant<SMoveCommand, Result> SMoveHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 3) {
        return Result::Error("wrong number of arguments");
    }

    return SMoveCommand{database, args[0], args[1], args[2]};
}

std::variant<SDiffQuery, Result> SDiffHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.empty()) {
        return Result::Error("wrong number of arguments");
    }

    return SDiffQuery{database, args[0], args.subspan(1)};
}

std::variant<SUnionQuery, Result> SUnionHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.empty()) {
        return Result::Error("wrong number of arguments");
    }

    return SUnionQuery{database, args};
}

std::variant<SInterQuery, Result> SInterHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.empty()) {
        return Result::Error("wrong number of arguments");
    }

    return SInterQuery{database, args[0], args.subspan(1)};
}
