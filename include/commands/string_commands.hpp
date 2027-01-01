#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

#include <string>
#include <string_view>
#include <span>
#include <cctype>

struct SetCommand {
    DataBase& database;
    std::string key;
    std::string value;
};

/**
 * @brief Replace a key with a string and clear its expiration.
 * @par Complexity
 * Linear in the string bytes copied, plus destruction of any old collection.
 * A configured memory limit can also require a scan of stored data.
 */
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

/**
 * @brief Return the string stored at a key.
 * @par Complexity
 * O(1) lookup, plus copying the returned string.
 */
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

/**
 * @brief Return the string length in bytes.
 * @par Complexity
 * O(1).
 */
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

/**
 * @brief Append a string and return the new length.
 * @par Complexity
 * Linear in the appended bytes. Reallocation can also copy the old string.
 * A configured memory limit can also require a scan of stored data.
 */
class AppendHandler {
public:
    static constexpr std::string_view kName = "APPEND";

    [[nodiscard]] static std::variant<AppendCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const AppendCommand& message);
};
