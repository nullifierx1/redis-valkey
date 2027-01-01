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

class ExistsHandler {
public:
    static constexpr std::string_view kName = "EXISTS";

    [[nodiscard]] static std::variant<ExistsQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return ExistsQuery{database, args};
    }

    [[nodiscard]] static Result Handle(const ExistsQuery& message);
};

struct TypeQuery {
    const DataBase& database;
    std::string key;
};

class TypeHandler {
public:
    static constexpr std::string_view kName = "TYPE";

    [[nodiscard]] static std::variant<TypeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return TypeQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const TypeQuery& message);
};

struct DelCommand {
    DataBase& database;
    std::span<const std::string> keys;
};

class DelHandler {
public:
    static constexpr std::string_view kName = "DEL";

    [[nodiscard]] static std::variant<DelCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return DelCommand{database, args};
    }

    [[nodiscard]] static Result Handle(const DelCommand& message);
};

struct DbSizeQuery {
    const DataBase& database;
};

class DbSizeHandler {
public:
    static constexpr std::string_view kName = "DBSIZE";

    [[nodiscard]] static std::variant<DbSizeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (!args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return DbSizeQuery{database};
    }

    [[nodiscard]] static Result Handle(const DbSizeQuery& message);
};

struct FlushDbCommand {
    DataBase& database;
};

class FlushDbHandler {
public:
    static constexpr std::string_view kName = "FLUSHDB";

    [[nodiscard]] static std::variant<FlushDbCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (!args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return FlushDbCommand{database};
    }

    [[nodiscard]] static Result Handle(const FlushDbCommand& message);
};

struct KeysQuery {
    const DataBase& database;
    std::string pattern;
};

class KeysHandler {
public:
    static constexpr std::string_view kName = "KEYS";

    [[nodiscard]] static std::variant<KeysQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return KeysQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const KeysQuery& message);
};

struct ExpireCommand {
    DataBase& database;
    std::string key;
    int64_t seconds;
};

class ExpireHandler {
public:
    static constexpr std::string_view kName = "EXPIRE";

    [[nodiscard]] static std::variant<ExpireCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        auto seconds = common_detail::ParseSeconds(args[1]);
        if (!seconds.has_value()) {
            return Result::Error("invalid expire time");
        }

        return ExpireCommand{database, args[0], seconds.value()};
    }

    [[nodiscard]] static Result Handle(const ExpireCommand& message);
};

struct TtlQuery {
    const DataBase& database;
    std::string key;
};

class TtlHandler {
public:
    static constexpr std::string_view kName = "TTL";

    [[nodiscard]] static std::variant<TtlQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return TtlQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const TtlQuery& message);
};

struct MemoryUsageQuery {
    const DataBase& database;
    std::string key;
};

class MemoryUsageHandler {
public:
    static constexpr std::string_view kName = "MEMORY USAGE";

    [[nodiscard]] static std::variant<MemoryUsageQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return MemoryUsageQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const MemoryUsageQuery& message);
};

struct ConfigSetCommand {
    DataBase& database;
    size_t bytes;
};

class ConfigSetHandler {
public:
    static constexpr std::string_view kName = "CONFIG SET";

    [[nodiscard]] static std::variant<ConfigSetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        if (args[0] != "maxmemory") {
            return Result::Error("unsupported config parameter");
        }

        auto bytes = common_detail::ParseMemorySize(args[1]);
        if (!bytes.has_value()) {
            return Result::Error("invalid maxmemory value");
        }

        return ConfigSetCommand{database, bytes.value()};
    }

    [[nodiscard]] static Result Handle(const ConfigSetCommand& message);
};

struct ConfigGetQuery {
    const DataBase& database;
};

class ConfigGetHandler {
public:
    static constexpr std::string_view kName = "CONFIG GET";

    [[nodiscard]] static std::variant<ConfigGetQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        if (args[0] != "maxmemory") {
            return Result::Error("unsupported config parameter");
        }

        return ConfigGetQuery{database};
    }

    [[nodiscard]] static Result Handle(const ConfigGetQuery& message);
};
