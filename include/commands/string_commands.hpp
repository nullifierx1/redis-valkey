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

class SetHandler {
public:
    static constexpr std::string_view kName = "SET";

    [[nodiscard]] static std::variant<SetCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        return SetCommand{database, args[0], args[1]};
    }

    [[nodiscard]] static Result Handle(const SetCommand& message);
};

struct GetQuery {
    const DataBase& database;
    std::string key;
};

class GetHandler {
public:
    static constexpr std::string_view kName = "GET";

    [[nodiscard]] static std::variant<GetQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return GetQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const GetQuery& message);
};

struct StrLenQuery {
    const DataBase& database;
    std::string key;
};

class StrLenHandler {
public:
    static constexpr std::string_view kName = "STRLEN";

    [[nodiscard]] static std::variant<StrLenQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return StrLenQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const StrLenQuery& message);
};

struct AppendCommand {
    DataBase& database;
    std::string key;
    std::string value;
};

class AppendHandler {
public:
    static constexpr std::string_view kName = "APPEND";

    [[nodiscard]] static std::variant<AppendCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        return AppendCommand{database, args[0], args[1]};
    }

    [[nodiscard]] static Result Handle(const AppendCommand& message);
};
