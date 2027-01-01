#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

// Bounds assume average hash lookup and bounded key/member comparisons.
// D: database keys, N: elements across involved values, K: arguments or returned elements.
// M: geo matches, B: bytes copied or parsed, P: optional full memory-budget scan.

struct SAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> values;
};

// Complexity: O(K log(N + K + 1) + B + P).
class SAddHandler {
public:
    static constexpr std::string_view kName = "SADD";

    [[nodiscard]] static std::variant<SAddCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SAddCommand& message);
};

struct SMembersQuery {
    const DataBase& database;
    std::string key;
};

// Complexity: O(N + B).
class SMembersHandler {
public:
    static constexpr std::string_view kName = "SMEMBERS";

    [[nodiscard]] static std::variant<SMembersQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SMembersQuery& message);
};

struct SCardQuery {
    const DataBase& database;
    std::string key;
};

// Complexity: O(1).
class SCardHandler {
public:
    static constexpr std::string_view kName = "SCARD";

    [[nodiscard]] static std::variant<SCardQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SCardQuery& message);
};

struct SIsMemberQuery {
    const DataBase& database;
    std::string key;
    std::string member;
};

// Complexity: O(log(N + 1)) comparisons.
class SIsMemberHandler {
public:
    static constexpr std::string_view kName = "SISMEMBER";

    [[nodiscard]] static std::variant<SIsMemberQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SIsMemberQuery& message);
};

struct SRemCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> values;
};

// Complexity: O(K log(N + 1)) comparisons.
class SRemHandler {
public:
    static constexpr std::string_view kName = "SREM";

    [[nodiscard]] static std::variant<SRemCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SRemCommand& message);
};

struct SMoveCommand {
    DataBase& database;
    std::string source;
    std::string destination;
    std::string member;
};

// Complexity: O(log(N + 1) + B + P).
class SMoveHandler {
public:
    static constexpr std::string_view kName = "SMOVE";

    [[nodiscard]] static std::variant<SMoveCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SMoveCommand& message);
};

struct SDiffQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> another_keys;
};

// Complexity: O(K * N log(N + 1) + B).
class SDiffHandler {
public:
    static constexpr std::string_view kName = "SDIFF";

    [[nodiscard]] static std::variant<SDiffQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SDiffQuery& message);
};

struct SUnionQuery {
    const DataBase& database;
    std::span<const std::string> keys;
};

// Complexity: O(N log(N + 1) + B).
class SUnionHandler {
public:
    static constexpr std::string_view kName = "SUNION";

    [[nodiscard]] static std::variant<SUnionQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SUnionQuery& message);
};

struct SInterQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> another_keys;
};

// Complexity: O(K * N log(N + 1) + B).
class SInterHandler {
public:
    static constexpr std::string_view kName = "SINTER";

    [[nodiscard]] static std::variant<SInterQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SInterQuery& message);
};
