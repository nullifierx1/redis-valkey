#pragma once

#include <commands/list_write_messages.hpp>
#include <commands/list_read_messages.hpp>
#include <database/database.hpp>

#include <optional>
#include <string_view>
#include <type_traits>

template <typename Command>
class ListPushHandler {
    static_assert(std::is_same_v<Command, LPushCommand> ||
                  std::is_same_v<Command, RPushCommand>);

public:
    static constexpr std::string_view kName =
        std::is_same_v<Command, LPushCommand> ? "LPUSH" : "RPUSH";

    [[nodiscard]] static std::variant<Command, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 2) return Result::Error("wrong number of arguments");
        return Command{database, args.front(), args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const Command& command) {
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
};

using LPushHandler = ListPushHandler<LPushCommand>;
using RPushHandler = ListPushHandler<RPushCommand>;

class LLenHandler {
public:
    static constexpr std::string_view kName = "LLEN";

    [[nodiscard]] static std::variant<LLenQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) return Result::Error("wrong number of arguments");
        return LLenQuery{database, args.front()};
    }

    [[nodiscard]] static Result Handle(const LLenQuery& query) {
        const auto* value = query.database.ReadItem(query.key);
        if (!value) return Result::Integer(0);

        const auto* list = std::get_if<ListValue>(&value->value);
        if (!list) return Result::Error("wrong type");
        return Result::Integer(static_cast<int64_t>(list->data.size()));
    }
};
