#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

struct SAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> values;
};

/**
 * @brief Add members and return how many were new.
 * @par Complexity
 * Logarithmic per insertion in the size of the set.
 * A configured memory limit can also require a scan of stored data.
 */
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

/**
 * @brief Return all members of the set.
 * @par Complexity
 * O(N), where N is the set size.
 */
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

/**
 * @brief Return the number of members in the set.
 * @par Complexity
 * O(1).
 */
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

/**
 * @brief Check whether the set contains a member.
 * @par Complexity
 * O(log N), where N is the set size. The backing set is ordered.
 */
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

/**
 * @brief Remove the given members from the set.
 * @par Complexity
 * Logarithmic per requested member in the size of the set.
 */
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

/**
 * @brief Move a member from one set to another.
 * @par Complexity
 * Logarithmic in the sizes of the two sets.
 * A configured memory limit can also require a scan of stored data.
 */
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

/**
 * @brief Return the first set minus the remaining sets.
 * @par Complexity
 * Each subtraction scans the two inputs and builds a new ordered set.
 */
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

/**
 * @brief Return the union of the input sets.
 * @par Complexity
 * O(N log N), where N is the total number of input members.
 */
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

/**
 * @brief Return the members shared by all input sets.
 * @par Complexity
 * Each intersection scans the two inputs and builds a new ordered set.
 */
class SInterHandler {
public:
    static constexpr std::string_view kName = "SINTER";

    [[nodiscard]] static std::variant<SInterQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const SInterQuery& message);
};
