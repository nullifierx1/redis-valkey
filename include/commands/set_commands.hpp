#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

struct SAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> values;
};

class SAddHandler {
public:
    static constexpr std::string_view kName = "SADD";

    [[nodiscard]] static std::variant<SAddCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 2) {
            return Result::Error("wrong number of arguments");
        }

        return SAddCommand{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const SAddCommand& message);
};

struct SMembersQuery {
    const DataBase& database;
    std::string key;
};

class SMembersHandler {
public:
    static constexpr std::string_view kName = "SMEMBERS";

    [[nodiscard]] static std::variant<SMembersQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return SMembersQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const SMembersQuery& message);
};

struct SCardQuery {
    const DataBase& database;
    std::string key;
};

class SCardHandler {
public:
    static constexpr std::string_view kName = "SCARD";

    [[nodiscard]] static std::variant<SCardQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 1) {
            return Result::Error("wrong number of arguments");
        }

        return SCardQuery{database, args[0]};
    }

    [[nodiscard]] static Result Handle(const SCardQuery& message);
};

struct SIsMemberQuery {
    const DataBase& database;
    std::string key;
    std::string member;
};

class SIsMemberHandler {
public:
    static constexpr std::string_view kName = "SISMEMBER";

    [[nodiscard]] static std::variant<SIsMemberQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 2) {
            return Result::Error("wrong number of arguments");
        }

        return SIsMemberQuery{database, args[0], args[1]};
    }

    [[nodiscard]] static Result Handle(const SIsMemberQuery& message);
};

struct SRemCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> values;
};

class SRemHandler {
public:
    static constexpr std::string_view kName = "SREM";

    [[nodiscard]] static std::variant<SRemCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 2) {
            return Result::Error("wrong number of arguments");
        }

        return SRemCommand{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const SRemCommand& message);
};

struct SMoveCommand {
    DataBase& database;
    std::string source;
    std::string destination;
    std::string member;
};

class SMoveHandler {
public:
    static constexpr std::string_view kName = "SMOVE";

    [[nodiscard]] static std::variant<SMoveCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 3) {
            return Result::Error("wrong number of arguments");
        }

        return SMoveCommand{database, args[0], args[1], args[2]};
    }

    [[nodiscard]] static Result Handle(const SMoveCommand& message);
};

struct SDiffQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> another_keys;
};

class SDiffHandler {
public:
    static constexpr std::string_view kName = "SDIFF";

    [[nodiscard]] static std::variant<SDiffQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return SDiffQuery{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const SDiffQuery& message);
};

struct SUnionQuery {
    const DataBase& database;
    std::span<const std::string> keys;
};

class SUnionHandler {
public:
    static constexpr std::string_view kName = "SUNION";

    [[nodiscard]] static std::variant<SUnionQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return SUnionQuery{database, args};
    }

    [[nodiscard]] static Result Handle(const SUnionQuery& message);
};

struct SInterQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> another_keys;
};

class SInterHandler {
public:
    static constexpr std::string_view kName = "SINTER";

    [[nodiscard]] static std::variant<SInterQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return SInterQuery{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const SInterQuery& message);
};
