#include <handlers/list_operation_handlers.hpp>
#include <commands/list_commands.hpp>
#include <algorithm>
#include <types/result.hpp>
#include <types/db_value.hpp>
#include <database/item.hpp>
#include <database/database.hpp>

#include <utility>
#include <variant>
#include <cstdint>
#include <optional>
#include <string>
#include <span>
#include <cstddef>
#include <vector>

static Result PopList(
    DataBase& database,
    const std::string& key,
    std::optional<size_t> count,
    bool from_front)
{
    RedisItem* item = database.FindItem(key);
    if (item == nullptr) {
        return count.has_value() ? Result::Array({}) : Result::Nil();
    }

    auto* list = std::get_if<ListValue>(&item->value);
    if (list == nullptr) return DataBase::WrongTypeError();

    if (!count.has_value()) {
        std::string value = DataBase::PopOneValue(*list, from_front);
        database.EraseListIfEmpty(key, *list);
        return Result::String(std::move(value));
    }

    std::vector<std::string> values =
        DataBase::PopManyValues(*list, count.value(), from_front);

    database.EraseListIfEmpty(key, *list);
    return Result::Array(std::move(values));
}

Result LIndexHandler::Handle(const LIndexQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& index = message.index;

    const RedisItem* item = database.ReadItem(key);
    if (item == nullptr) return Result::Nil();

    const auto* list = std::get_if<ListValue>(&item->value);
    if (list == nullptr) {
        return DataBase::WrongTypeError();
    }

    auto normalized = DataBase::NormalizeListIndex(index, list->data.size());
    if (!normalized.has_value()) {
        return Result::Nil();
    }

    return Result::String(list->data[normalized.value()]);
}

Result LSetHandler::Handle(const LSetCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& index = message.index;
    const auto& value = message.value;

    RedisItem* item = database.FindItem(key);
    if (item == nullptr) return Result::Error("no such key");

    auto* list = std::get_if<ListValue>(&item->value);
    if (list == nullptr) return DataBase::WrongTypeError();

    auto normalized = DataBase::NormalizeListIndex(index, list->data.size());
    if (!normalized.has_value()) {
        return Result::Error("index out of range");
    }

    const std::string& old_value = list->data[normalized.value()];
    if (value.size() > old_value.size() &&
        database.PossibleToAdd(value.size() - old_value.size())) {
        return DataBase::OomError();
    }

    list->data[normalized.value()] = value;
    return Result::Done();
}

Result LPopHandler::Handle(const LPopCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& count = message.count;

    return PopList(database, key, count, true);
}

Result RPopHandler::Handle(const RPopCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& count = message.count;

    return PopList(database, key, count, false);
}

Result LInsertHandler::Handle(const LInsertCommand& message) {
    auto& database = message.database;
    const auto& key = message.key;
    const auto& insert_before = message.insert_before;
    const auto& pivot = message.pivot;
    const auto& value = message.value;

    RedisItem* item = database.FindItem(key);
    if (item == nullptr) return Result::Integer(0); // doesn't exists

    auto* list = std::get_if<ListValue>(&item->value);
    if (list == nullptr) return DataBase::WrongTypeError();

    auto pivot_pos = std::find(
        list->data.begin(),
        list->data.end(),
        pivot
    );

    if (pivot_pos == list->data.end()) {
        return Result::Integer(-1); // pivot wasn't found
    }

    auto insert_pos = pivot_pos;
    if (!insert_before) ++insert_pos;

    if (database.PossibleToAdd(sizeof(value) + value.size())) return DataBase::OomError();

    list->data.insert(insert_pos, value);
    return Result::Integer(static_cast<int64_t>(list->data.size()));
}

Result LRangeHandler::Handle(const LRangeQuery& message) {
    auto& database = message.database;
    const auto& key = message.key;
    auto start = message.start;
    auto stop = message.stop;

    auto item = database.ReadItem(key);
    if (!item) return Result::Array({});

    const auto* list = std::get_if<ListValue>(&item->value);
    if (!list) return DataBase::WrongTypeError();

    const int64_t size = static_cast<int64_t>(list->data.size());

    if (start < 0) start += size;
    if (stop < 0) stop += size;


    start = std::max<int64_t>(0, start);
    stop = std::min<int64_t>(size - 1, stop);

    if (start > stop || start >= size) {
        return Result::Array({});
    }

    auto begin = list->data.begin() + start;
    auto end = list->data.begin() + stop + 1;

    return Result::Array(std::vector<std::string>(begin, end));
}

std::variant<LIndexQuery, Result> LIndexHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    auto index = list_detail::ParseIndex(args[1]);
    if (!index.has_value()) {
        return Result::Error("invalid index");
    }

    return LIndexQuery{database, args[0], index.value()};
}

std::variant<LSetCommand, Result> LSetHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 3) {
        return Result::Error("wrong number of arguments");
    }

    auto index = list_detail::ParseIndex(args[1]);
    if (!index.has_value()) {
        return Result::Error("invalid index");
    }

    return LSetCommand{database, args[0], index.value(), args[2]};
}

std::variant<LPopCommand, Result> LPopHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1 && args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    if (args.size() == 1) {
        return LPopCommand{database, args[0], std::nullopt};
    }

    auto count = list_detail::ParseCount(args[1]);
    if (!count.has_value()) {
        return Result::Error("invalid count");
    }

    return LPopCommand{database, args[0], count};
}

std::variant<RPopCommand, Result> RPopHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1 && args.size() != 2) {
        return Result::Error("wrong number of arguments");
    }

    if (args.size() == 1) {
        return RPopCommand{database, args[0], std::nullopt};
    }

    auto count = list_detail::ParseCount(args[1]);
    if (!count.has_value()) {
        return Result::Error("invalid count");
    }

    return RPopCommand{database, args[0], count};
}

std::variant<LInsertCommand, Result> LInsertHandler::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 4) {
        return Result::Error("wrong number of arguments");
    }

    auto insert_before = list_detail::ParseInsertPosition(args[1]);
    if (!insert_before.has_value()) {
        return Result::Error("invalid insert position");
    }

    return LInsertCommand{database, args[0], insert_before.value(),
        args[2], args[3]};
}

std::variant<LRangeQuery, Result> LRangeHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 3) {
        return Result::Error("wrong number of arguments");
    }

    auto start = list_detail::ParseIndex(args[1]);
    auto stop = list_detail::ParseIndex(args[2]);

    if (!start.has_value() || !stop.has_value()) {
        return Result::Error("invalid index");
    }

    return LRangeQuery{database, args[0], start.value(), stop.value()};
}

template <typename Command>
std::variant<Command, Result> ListPushHandler<Command>::Parse(
    DataBase& database, std::span<const std::string> args
) {
    if (args.size() < 2) return Result::Error("wrong number of arguments");
    return Command{database, args.front(), args.subspan(1)};
}

template <typename Command>
Result ListPushHandler<Command>::Handle(const Command& command) {
    ListValue next;
    if (const auto* stored = command.database.ReadItem(command.key)) {
        const auto* list = std::get_if<ListValue>(&stored->value);
        if (!list) return Result::Error("wrong type");
        next = *list;
    }

    for (const auto& value : command.values) {
        if constexpr (std::is_same_v<Command, LPushCommand>) {
            next.data.push_front(value);
        } else {
            next.data.push_back(value);
        }
    }

    const auto length = static_cast<int64_t>(next.data.size());
    const auto status = command.database.WriteValue(
        command.key, Value{std::move(next)}, DataBase::ExpirationPolicy::Preserve
    );
    if (status == DataBase::WriteStatus::OutOfMemory) {
        return Result::Error("OOM command not allowed when used memory > 'maxmemory'");
    }
    return Result::Integer(length);
}

std::variant<LLenQuery, Result> LLenHandler::Parse(
    const DataBase& database, std::span<const std::string> args
) {
    if (args.size() != 1) return Result::Error("wrong number of arguments");
    return LLenQuery{database, args.front()};
}

Result LLenHandler::Handle(const LLenQuery& query) {
    const auto* value = query.database.ReadItem(query.key);
    if (!value) return Result::Integer(0);

    const auto* list = std::get_if<ListValue>(&value->value);
    if (!list) return Result::Error("wrong type");
    return Result::Integer(static_cast<int64_t>(list->data.size()));
}

template class ListPushHandler<LPushCommand>;

template class ListPushHandler<RPushCommand>;
