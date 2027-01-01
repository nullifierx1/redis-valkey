#pragma once

#include <commands/list_write_messages.hpp>
#include <commands/list_read_messages.hpp>
#include <database/database.hpp>

#include <optional>
#include <string_view>
#include <type_traits>

/**
 * @brief Insert elements at the head or tail of a list.
 * @par Complexity
 * O(N + M) for N existing elements and M new elements. Valkey only traverses the new elements.
 * A configured memory limit can also require a scan of stored data.
 */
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

/**
 * @brief Return the number of elements in the list.
 * @par Complexity
 * O(1).
 */
class LLenHandler {
public:
    static constexpr std::string_view kName = "LLEN";

    [[nodiscard]] static std::variant<LLenQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LLenQuery& query);
};