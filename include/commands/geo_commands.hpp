#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

// Bounds assume average hash lookup and bounded key/member comparisons.
// D: database keys, N: elements across involved values, K: arguments or returned elements.
// M: geo matches, B: bytes copied or parsed, P: optional full memory-budget scan.

struct GeoAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> locations;
};

// Complexity: O(K + B + P).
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

// Complexity: O(K + B).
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

// Complexity: O(1) for the distance calculation.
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

// Complexity: O(N + K + M log(M + 1) + B) when sorting.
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

// Complexity: O(N + K + M log(M + 1) + B + P) when sorting, plus destruction of the old destination.
class GeoSearchStoreHandler {
public:
    static constexpr std::string_view kName = "GEOSEARCHSTORE";

    [[nodiscard]] static std::variant<GeoSearchStoreCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    );

    [[nodiscard]] static Result Handle(const GeoSearchStoreCommand& message);
};
