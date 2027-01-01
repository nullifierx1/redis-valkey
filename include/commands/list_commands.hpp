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

// Bounds assume average hash lookup and bounded key/member comparisons.
// D: database keys, N: elements across involved values, K: arguments or returned elements.
// M: geo matches, B: bytes copied or parsed, P: optional full memory-budget scan.

struct LIndexQuery {
    const DataBase& database;
    std::string key;
    int64_t index;
};

// Complexity: O(B) for copying the returned element.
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

// Complexity: O(B + P).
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

// Complexity: O(K + B).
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

// Complexity: O(K + B).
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

// Complexity: O(N + B + P).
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

// Complexity: O(K + B).
class LRangeHandler {
public:
    static constexpr std::string_view kName = "LRANGE";

    [[nodiscard]] static std::variant<LRangeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const LRangeQuery& message);
};
