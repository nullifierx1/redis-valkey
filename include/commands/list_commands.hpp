#pragma once

#include <handlers/operation_adapter.hpp>
#include <commands/detail/number_parser.hpp>
#include <database/database.hpp>

#include <optional>
#include <cctype>
#include <cstddef>
#include <string>
#include <span>
#include <string_view>
#include <cstdint>

namespace list_detail {

[[nodiscard]] inline std::optional<size_t> ParseCount(const std::string& text) {
    return NumberParser::ParseNonNegativeDecimal<size_t>(text);
}

[[nodiscard]] inline std::optional<int64_t> ParseIndex(const std::string& text) {
    return NumberParser::ParseSignedDecimal<int64_t>(text);
}

inline std::optional<bool> ParseInsertPosition(const std::string& text) {
    if (text == "BEFORE" || text == "before") {
        return true;
    }

    if (text == "AFTER" || text == "after") {
        return false;
    }

    return std::nullopt;
}

}  // namespace list_detail

struct LIndexQuery {
    const DataBase& database;
    std::string key;
    int64_t index;
};

/**
 * @brief Return the list element at the given index.
 * @par Complexity
 * O(1) deque indexing, plus copying the element.
 */
class LIndexHandler {
public:
    static constexpr std::string_view kName = "LINDEX";

    [[nodiscard]] static std::variant<LIndexQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LIndexQuery& message);
};

struct LSetCommand {
    DataBase& database;
    std::string key;
    int64_t index;
    std::string value;
};

/**
 * @brief Replace the list element at the given index.
 * @par Complexity
 * O(1) deque indexing, plus copying the replacement.
 * A configured memory limit can also require a scan of stored data.
 */
class LSetHandler {
public:
    static constexpr std::string_view kName = "LSET";

    [[nodiscard]] static std::variant<LSetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LSetCommand& message);
};

struct LPopCommand {
    DataBase& database;
    std::string key;
    std::optional<size_t> count;
};

/**
 * @brief Remove and return elements from the head of the list.
 * @par Complexity
 * O(N), where N is the number of elements removed.
 */
class LPopHandler {
public:
    static constexpr std::string_view kName = "LPOP";

    [[nodiscard]] static std::variant<LPopCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LPopCommand& message);
};

struct RPopCommand {
    DataBase& database;
    std::string key;
    std::optional<size_t> count;
};

/**
 * @brief Remove and return elements from the tail of the list.
 * @par Complexity
 * O(N), where N is the number of elements removed.
 */
class RPopHandler {
public:
    static constexpr std::string_view kName = "RPOP";

    [[nodiscard]] static std::variant<RPopCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const RPopCommand& message);
};

struct LInsertCommand {
    DataBase& database;
    std::string key;
    bool insert_before;
    std::string pivot;
    std::string value;
};

/**
 * @brief Insert a value before or after a pivot.
 * @par Complexity
 * O(N), where N is the list length.
 * A configured memory limit can also require a scan of stored data.
 */
class LInsertHandler {
public:
    static constexpr std::string_view kName = "LINSERT";

    [[nodiscard]] static std::variant<LInsertCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LInsertCommand& message);
};

struct LRangeQuery {
    const DataBase& database;
    std::string key;
    int64_t start;
    int64_t stop;
};

/**
 * @brief Return an inclusive range of list elements.
 * @par Complexity
 * O(N), where N is the number of elements returned. The deque supports direct indexing.
 */
class LRangeHandler {
public:
    static constexpr std::string_view kName = "LRANGE";

    [[nodiscard]] static std::variant<LRangeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LRangeQuery& message);
};
