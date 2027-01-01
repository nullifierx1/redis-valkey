#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>

struct GeoAddCommand {
    DataBase& database;
    std::string key;
    std::span<const std::string> locations;
};

class GeoAddHandler {
public:
    static constexpr std::string_view kName = "GEOADD";

    [[nodiscard]] static std::variant<GeoAddCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 4 || args.size() % 3 != 1) {
            return Result::Error("wrong number of arguments");
        }

        return GeoAddCommand{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const GeoAddCommand& message);
};

struct GeoPosQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> locations;
};

class GeoPosHandler {
public:
    static constexpr std::string_view kName = "GEOPOS";

    [[nodiscard]] static std::variant<GeoPosQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 2) {
            return Result::Error("wrong number of arguments");
        }

        return GeoPosQuery{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const GeoPosQuery& message);
};

struct GeoDistQuery {
    const DataBase& database;
    std::string key;
    std::string member1;
    std::string member2;
    std::string unit;
};

class GeoDistHandler {
public:
    static constexpr std::string_view kName = "GEODIST";

    [[nodiscard]] static std::variant<GeoDistQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() != 3 && args.size() != 4) {
            return Result::Error("wrong number of arguments");
        }

        const std::string unit = args.size() == 4 ? args[3] : "m";
        return GeoDistQuery{database, args[0], args[1], args[2], unit};
    }

    [[nodiscard]] static Result Handle(const GeoDistQuery& message);
};

struct GeoSearchQuery {
    const DataBase& database;
    std::string key;
    std::span<const std::string> args;
};

class GeoSearchHandler {
public:
    static constexpr std::string_view kName = "GEOSEARCH";

    [[nodiscard]] static std::variant<GeoSearchQuery, Result> Parse(
        const DataBase& database, std::span<const std::string> args
    ) {
        if (args.empty()) {
            return Result::Error("wrong number of arguments");
        }

        return GeoSearchQuery{database, args[0], args.subspan(1)};
    }

    [[nodiscard]] static Result Handle(const GeoSearchQuery& message);
};

struct GeoSearchStoreCommand {
    DataBase& database;
    std::string dest;
    std::string source;
    std::span<const std::string> args;
};

class GeoSearchStoreHandler {
public:
    static constexpr std::string_view kName = "GEOSEARCHSTORE";

    [[nodiscard]] static std::variant<GeoSearchStoreCommand, Result> Parse(
        DataBase& database, std::span<const std::string> args
    ) {
        if (args.size() < 8) {
            return Result::Error("wrong number of arguments");
        }

        return GeoSearchStoreCommand{database, args[0], args[1], args.subspan(2)};
    }

    [[nodiscard]] static Result Handle(const GeoSearchStoreCommand& message);
};
