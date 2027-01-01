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

class LIndexHandler {
public:
    static constexpr std::string_view kName = "LINDEX";

    [[nodiscard]] static std::variant<LIndexQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        auto index = list_detail::ParseIndex(args[1]);
        if (!index.has_value()) {
            return Result::Error("invalid index");
        }

        return LIndexQuery{database, args[0], index.value()};
    }

    [[nodiscard]] static Result Handle(const LIndexQuery& message);
};

struct LSetCommand {
    DataBase& database;
    std::string key;
    int64_t index;
    std::string value;
};

class LSetHandler {
public:
    static constexpr std::string_view kName = "LSET";

    [[nodiscard]] static std::variant<LSetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 3) {
            return Result::Error("wrong number of arguments");
        }

        auto index = list_detail::ParseIndex(args[1]);
        if (!index.has_value()) {
            return Result::Error("invalid index");
        }

        return LSetCommand{database, args[0], index.value(), args[2]};
    }

    [[nodiscard]] static Result Handle(const LSetCommand& message);
};

struct LPopCommand {
    DataBase& database;
    std::string key;
    std::optional<size_t> count;
};

class LPopHandler {
public:
    static constexpr std::string_view kName = "LPOP";

    [[nodiscard]] static std::variant<LPopCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1 && args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        if (args.size() == 1) {
            return LPopCommand{database, args[0], std::nullopt};
        }

        auto count = list_detail::ParseCount(args[1]);
        if (!count.has_value()) {
            return Result::Error("invalid count");
        }

        return LPopCommand{database, args[0], count};
    }

    [[nodiscard]] static Result Handle(const LPopCommand& message);
};

struct RPopCommand {
    DataBase& database;
    std::string key;
    std::optional<size_t> count;
};

class RPopHandler {
public:
    static constexpr std::string_view kName = "RPOP";

    [[nodiscard]] static std::variant<RPopCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1 && args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        if (args.size() == 1) {
            return RPopCommand{database, args[0], std::nullopt};
        }

        auto count = list_detail::ParseCount(args[1]);
        if (!count.has_value()) {
            return Result::Error("invalid count");
        }

        return RPopCommand{database, args[0], count};
    }

    [[nodiscard]] static Result Handle(const RPopCommand& message);
};

struct LInsertCommand {
    DataBase& database;
    std::string key;
    bool insert_before;
    std::string pivot;
    std::string value;
};

class LInsertHandler {
public:
    static constexpr std::string_view kName = "LINSERT";

    [[nodiscard]] static std::variant<LInsertCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 4) {
            return Result::Error("wrong number of arguments");
        }

        auto insert_before = list_detail::ParseInsertPosition(args[1]);
        if (!insert_before.has_value()) {
            return Result::Error("invalid insert position");
        }

        return LInsertCommand{database, args[0], insert_before.value(),
            args[2], args[3]};
    }

    [[nodiscard]] static Result Handle(const LInsertCommand& message);
};

struct LRangeQuery {
    const DataBase& database;
    std::string key;
    int64_t start;
    int64_t stop;
};

class LRangeHandler {
public:
    static constexpr std::string_view kName = "LRANGE";

    [[nodiscard]] static std::variant<LRangeQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 3) {
            return Result::Error("wrong number of arguments");
        }

        auto start = list_detail::ParseIndex(args[1]);
        auto stop = list_detail::ParseIndex(args[2]);

        if (!start.has_value() || !stop.has_value()) {
            return Result::Error("invalid index");
        }

        return LRangeQuery{database, args[0], start.value(), stop.value()};
    }

    [[nodiscard]] static Result Handle(const LRangeQuery& message);
};
