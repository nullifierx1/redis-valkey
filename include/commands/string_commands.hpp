#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

#include <string>
#include <string_view>
#include <span>
#include <cctype>

// Bounds assume average hash lookup and bounded key/member comparisons.
// D: database keys, N: elements across involved values, K: arguments or returned elements.
// M: geo matches, B: bytes copied or parsed, P: optional full memory-budget scan.

struct SetCommand {
    DataBase& database;
    std::string key;
    std::string value;
};

// Complexity: O(B + P) for copying/releasing strings and the previous value.
class SetHandler {
public:
    static constexpr std::string_view kName = "SET";

    [[nodiscard]] static std::variant<SetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SetCommand& message);
};

struct GetQuery {
    const DataBase& database;
    std::string key;
};

// Complexity: O(B) for copying the returned string.
class GetHandler {
public:
    static constexpr std::string_view kName = "GET";

    [[nodiscard]] static std::variant<GetQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GetQuery& message);
};

struct StrLenQuery {
    const DataBase& database;
    std::string key;
};

// Complexity: O(1).
class StrLenHandler {
public:
    static constexpr std::string_view kName = "STRLEN";

    [[nodiscard]] static std::variant<StrLenQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const StrLenQuery& message);
};

struct AppendCommand {
    DataBase& database;
    std::string key;
    std::string value;
};

// Complexity: O(B + N) worst case on reallocation.
class AppendHandler {
public:
    static constexpr std::string_view kName = "APPEND";

    [[nodiscard]] static std::variant<AppendCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const AppendCommand& message);
};
