#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

struct GeoAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> locations;
};

/**
 * Add or update geographic members.
 *
 * Complexity: O(N) on average for N input members using hash lookups.
 * A configured memory limit can also require a scan of stored data.
 */
class GeoAddHandler {
public:
    static constexpr std::string_view kName = "GEOADD";

    [[nodiscard]] static std::variant<GeoAddCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoAddCommand& message);
};

struct GeoPosQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> locations;
};

/**
 * Return the coordinates of the requested members.
 *
 * Complexity: O(N), where N is the number of requested members.
 */
class GeoPosHandler {
public:
    static constexpr std::string_view kName = "GEOPOS";

    [[nodiscard]] static std::variant<GeoPosQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoPosQuery& message);
};

struct GeoDistQuery {
    const DataBase& database;
    std::string key;
    std::string member1;
    std::string member2;
    std::string unit;
};

/**
 * Return the distance between two geographic members.
 *
 * Complexity: O(1).
 */
class GeoDistHandler {
public:
    static constexpr std::string_view kName = "GEODIST";

    [[nodiscard]] static std::variant<GeoDistQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoDistQuery& message);
};

struct GeoSearchQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> args;
};

/**
 * Find geographic members within the search radius.
 *
 * Complexity: O(N) over indexed members, plus O(M log M) when sorting M matches.
 */
class GeoSearchHandler {
public:
    static constexpr std::string_view kName = "GEOSEARCH";

    [[nodiscard]] static std::variant<GeoSearchQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoSearchQuery& message);
};

struct GeoSearchStoreCommand {
    DataBase& database;
    std::string dest;
    std::string source;
    std::span<const std::string> args;
};

/**
 * Find geographic members and store the matches.
 *
 * Complexity: O(N) over indexed members, plus O(M log M) when sorting M matches and destruction of the old destination.
 * A configured memory limit can also require a scan of stored data.
 */
class GeoSearchStoreHandler {
public:
    static constexpr std::string_view kName = "GEOSEARCHSTORE";

    [[nodiscard]] static std::variant<GeoSearchStoreCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoSearchStoreCommand& message);
};
