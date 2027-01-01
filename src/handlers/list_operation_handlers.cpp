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
