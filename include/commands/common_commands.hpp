#pragma once

#include <handlers/operation_adapter.hpp>
#include <commands/detail/number_parser.hpp>
#include <database/database.hpp>

#include <limits>

namespace common_detail {

[[nodiscard]] inline std::optional<int64_t> ParseSeconds(const std::string& text) {
    return NumberParser::ParseNonNegativeDecimal<int64_t>(text);
}

inline std::optional<size_t> ParseMemorySize(const std::string& text) {
    if (text.empty()) return std::nullopt;

    size_t suffix_start = 0;
    while (suffix_start < text.size() &&
           std::isdigit(static_cast<unsigned char>(text[suffix_start]))) {
        ++suffix_start;
    }

    if (suffix_start == 0) return std::nullopt;

    size_t value = 0;
    for (size_t i = 0; i < suffix_start; ++i) {
        const size_t digit = static_cast<size_t>(text[i] - '0');
        if (value > (std::numeric_limits<size_t>::max() - digit) / 10) {
            return std::nullopt;
        }
        value = value * 10 + digit;
    }

    std::string suffix = text.substr(suffix_start);
    for (char& ch : suffix) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    size_t multiplier = 1;
    if (suffix.empty() || suffix == "b") {
        multiplier = 1;
    } else if (suffix == "kb") {
        multiplier = 1024;
    } else if (suffix == "mb") {
        multiplier = 1024 * 1024;
    } else if (suffix == "gb") {
        multiplier = 1024 * 1024 * 1024;
    } else {
        return std::nullopt;
    }

    if (value > std::numeric_limits<size_t>::max() / multiplier) {
        return std::nullopt;
    }

    return value * multiplier;
}

} // namespace common_detail

struct ExistsQuery {
    const DataBase& database;
    std::span<const std::string> keys;
};

/**
 * @brief Count the existing keys among the arguments.
 * @par Complexity
 * O(N), where N is the number of keys passed.
 */
class ExistsHandler {
public:
    static constexpr std::string_view kName = "EXISTS";

    [[nodiscard]] static std::variant<ExistsQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const ExistsQuery& message);
};

struct TypeQuery {
    const DataBase& database;
    std::string key;
};

/**
 * @brief Report the stored value type.
 * @par Complexity
 * O(1).
 */
class TypeHandler {
public:
    static constexpr std::string_view kName = "TYPE";

    [[nodiscard]] static std::variant<TypeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const TypeQuery& message);
};

struct DelCommand {
    DataBase& database;
    std::span<const std::string> keys;
};

/**
 * @brief Remove the given keys and return how many existed.
 * @par Complexity
 * O(N) for N keys, plus destruction of their values.
 */
class DelHandler {
public:
    static constexpr std::string_view kName = "DEL";

    [[nodiscard]] static std::variant<DelCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const DelCommand& message);
};

struct DbSizeQuery {
    const DataBase& database;
};

/**
 * @brief Count the live keys in the database.
 * @par Complexity
 * O(N) over stored keys. Valkey documents O(1).
 */
class DbSizeHandler {
public:
    static constexpr std::string_view kName = "DBSIZE";

    [[nodiscard]] static std::variant<DbSizeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const DbSizeQuery& message);
};

struct FlushDbCommand {
    DataBase& database;
};

/**
 * @brief Remove all keys from the database.
 * @par Complexity
 * Linear in the number of keys and stored collection elements.
 */
class FlushDbHandler {
public:
    static constexpr std::string_view kName = "FLUSHDB";

    [[nodiscard]] static std::variant<FlushDbCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const FlushDbCommand& message);
};

struct KeysQuery {
    const DataBase& database;
    std::string pattern;
};

/**
 * @brief Find live keys matching the pattern.
 * @par Complexity
 * O(N) over keys for bounded matching cost. Regex matching can add work.
 */
class KeysHandler {
public:
    static constexpr std::string_view kName = "KEYS";

    [[nodiscard]] static std::variant<KeysQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const KeysQuery& message);
};

struct ExpireCommand {
    DataBase& database;
    std::string key;
    int64_t seconds;
};

/**
 * @brief Set a key expiration, or delete the key for a zero timeout.
 * @par Complexity
 * O(1) to set the timeout. Deletion also destroys the stored value.
 */
class ExpireHandler {
public:
    static constexpr std::string_view kName = "EXPIRE";

    [[nodiscard]] static std::variant<ExpireCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const ExpireCommand& message);
};

struct TtlQuery {
    const DataBase& database;
    std::string key;
};

/**
 * @brief Report the remaining lifetime in seconds.
 * @par Complexity
 * O(1).
 */
class TtlHandler {
public:
    static constexpr std::string_view kName = "TTL";

    [[nodiscard]] static std::variant<TtlQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const TtlQuery& message);
};

struct MemoryUsageQuery {
    const DataBase& database;
    std::string key;
};

/**
 * @brief Estimate the memory used by a key and its value.
 * @par Complexity
 * O(N) over the value elements. Valkey can sample collections.
 */
class MemoryUsageHandler {
public:
    static constexpr std::string_view kName = "MEMORY USAGE";

    [[nodiscard]] static std::variant<MemoryUsageQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const MemoryUsageQuery& message);
};

struct ConfigSetCommand {
    DataBase& database;
    size_t bytes;
};

/**
 * @brief Set the database memory limit.
 * @par Complexity
 * O(1) after parsing the value.
 */
class ConfigSetHandler {
public:
    static constexpr std::string_view kName = "CONFIG SET";

    [[nodiscard]] static std::variant<ConfigSetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const ConfigSetCommand& message);
};

struct ConfigGetQuery {
    const DataBase& database;
};

/**
 * @brief Read the database memory limit.
 * @par Complexity
 * O(1).
 */
class ConfigGetHandler {
public:
    static constexpr std::string_view kName = "CONFIG GET";

    [[nodiscard]] static std::variant<ConfigGetQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const ConfigGetQuery& message);
};
