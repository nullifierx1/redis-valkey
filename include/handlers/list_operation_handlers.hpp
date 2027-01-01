#pragma once

#include <commands/list_write_messages.hpp>
#include <commands/list_read_messages.hpp>
#include <database/database.hpp>

#include <optional>
#include <string_view>
#include <type_traits>

// Bounds assume average hash lookup and bounded key/member comparisons.
// D: database keys, N: elements across involved values, K: arguments or returned elements.
// M: geo matches, B: bytes copied or parsed, P: optional full memory-budget scan.

// LPUSH / RPUSH: O(N + K + B + P), including the copy of the existing list.
template <typename Command>
class ListPushHandler {
    static_assert(std::is_same_v<Command, LPushCommand> ||
                  std::is_same_v<Command, RPushCommand>);

public:
    static constexpr std::string_view kName =
        std::is_same_v<Command, LPushCommand> ? "LPUSH" : "RPUSH";

    [[nodiscard]] static std::variant<Command, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const Command& command);
};

using LPushHandler = ListPushHandler<LPushCommand>;
using RPushHandler = ListPushHandler<RPushCommand>;

// Complexity: O(1).
class LLenHandler {
public:
    static constexpr std::string_view kName = "LLEN";

    [[nodiscard]] static std::variant<LLenQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LLenQuery& query);
};