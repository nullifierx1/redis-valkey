#include "result_test_utils.hpp"

#include <database/database.hpp>

#include <gtest/gtest.h>

TEST(GeoCommands, GeoAddAddsAndUpdatesMembers) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo"
    })}), 0);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "Sicily"}), "geo");
}

TEST(GeoCommands, GeoAddRejectsInvalidCoordinatesAndWrongType) {
    DataBase db;

    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "bad", Args({"abc", "38.115556", "Palermo"})}),
        "invalid longitude or latitude"
    );
    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "bad", Args({"13.361389", "90", "Palermo"})}),
        "invalid longitude or latitude"
    );

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "plain", Args({"13.361389", "38.115556", "Palermo"})}),
        "wrong type"
    );
}

TEST(GeoCommands, GeoAddWrongTypeWinsOverMaxMemoryLimit) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "plain", Args({"13.361389", "38.115556", "Palermo"})}),
        "wrong type"
    );
    ExpectString(GetHandler::Handle(GetQuery{db, "plain"}), "value");
}

TEST(GeoCommands, GeoPosReturnsCoordinatesForEachRequestedMember) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    const auto positions = ExpectGeoPositions(
        GeoPosHandler::Handle(GeoPosQuery{db, "Sicily", Args({"Palermo", "Missing", "Catania"})}),
        3
    );

    ASSERT_TRUE(positions.values[0].has_value());
    EXPECT_EQ(positions.values[0]->longitude, "13.36");
    EXPECT_EQ(positions.values[0]->latitude, "38.12");
    EXPECT_FALSE(positions.values[1].has_value());
    ASSERT_TRUE(positions.values[2].has_value());
    EXPECT_EQ(positions.values[2]->longitude, "15.09");
    EXPECT_EQ(positions.values[2]->latitude, "37.50");
}

TEST(GeoCommands, GeoPosMissingKeyReturnsNilForEachRequestedMember) {
    DataBase db;

    const auto positions = ExpectGeoPositions(
        GeoPosHandler::Handle(GeoPosQuery{db, "missing", Args({"Palermo", "Catania"})}),
        2
    );
    EXPECT_FALSE(positions.values[0].has_value());
    EXPECT_FALSE(positions.values[1].has_value());
}

TEST(GeoCommands, GeoDistMatchesValkeyWithinSmallMeterEpsilon) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    constexpr double kEpsilonMeters = 10.0;

    ExpectDistanceMetersNear(
        GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Catania", "m"}),
        166274.1516,
        kEpsilonMeters
    );
    ExpectDistanceMetersNear(
        GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Catania", "km"}),
        166274.1516,
        kEpsilonMeters,
        1000.0
    );
    ExpectDistanceMetersNear(
        GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Catania", "mi"}),
        166274.1516,
        kEpsilonMeters,
        1609.344
    );
    ExpectDistanceMetersNear(
        GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Catania", "ft"}),
        166274.1516,
        kEpsilonMeters,
        0.3048
    );
    ExpectNil(GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Foo", "Bar", "m"}));
}

TEST(GeoCommands, GeoDistReturnsZeroForSameMember) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo"
    })}), 1);

    ExpectDistanceMetersNear(GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Palermo", "m"}), 0.0, 0.0001);
}

TEST(GeoCommands, GeoDistRejectsUnsupportedUnitAndWrongType) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectError(GeoDistHandler::Handle(GeoDistQuery{db, "Sicily", "Palermo", "Catania", "yard"}), "unsupported unit");

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(GeoDistHandler::Handle(GeoDistQuery{db, "plain", "Palermo", "Catania", "m"}), "wrong type");
}

TEST(GeoCommands, GeoSearchFindsMembersInsideRadius) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "100", "km"})}),
        {"Catania"}
    );
    ExpectArrayUnordered(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "200", "km"})}),
        {"Palermo", "Catania"}
    );
}

TEST(GeoCommands, GeoSearchSortsAndLimitsResults) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({
            "FROMLONLAT", "15", "37", "BYRADIUS", "200", "km", "ASC", "COUNT", "1"
        })}),
        {"Catania"}
    );
    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({
            "FROMLONLAT", "15", "37", "BYRADIUS", "200", "km", "DESC", "COUNT", "1"
        })}),
        {"Palermo"}
    );
}

TEST(GeoCommands, GeoSearchRejectsInvalidValuesAndWrongType) {
    DataBase db;

    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "bad", "37", "BYRADIUS", "100", "km"})}),
        "invalid longitude or latitude"
    );
    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "90", "BYRADIUS", "100", "km"})}),
        "invalid longitude or latitude"
    );
    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "-1", "km"})}),
        "invalid radius"
    );
    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "100", "yard"})}),
        "unsupported unit"
    );
    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({
            "FROMLONLAT", "15", "37", "BYRADIUS", "100", "km", "COUNT", "0"
        })}),
        "invalid count"
    );

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "plain", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "100", "km"})}),
        "wrong type"
    );
}

TEST(GeoCommands, GeoSearchStoreSavesLimitedSearchResult) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectInteger(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "Nearby", "Sicily", Args({
            "FROMLONLAT", "15", "37", "BYRADIUS", "200", "km", "ASC", "COUNT", "1"
        })}),
        1
    );
    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Nearby", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "200", "km"})}),
        {"Catania"}
    );
}

TEST(GeoCommands, GeoSearchStoreCanOverwriteSourceKey) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "Sicily", Args({
        "13.361389", "38.115556", "Palermo",
        "15.087269", "37.502669", "Catania"
    })}), 2);

    ExpectInteger(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "Sicily", "Sicily", Args({
            "FROMLONLAT", "15", "37", "BYRADIUS", "100", "km"
        })}),
        1
    );
    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "Sicily", Args({"FROMLONLAT", "15", "37", "BYRADIUS", "200", "km"})}),
        {"Catania"}
    );
}

TEST(GeoCommands, GeoAddAllowsBoundaryCoordinates) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({
        "-180", "-85.05112878", "min",
        "180", "85.05112878", "max"
    })}), 2);

    const auto positions = ExpectGeoPositions(GeoPosHandler::Handle(GeoPosQuery{db, "geo", Args({"min", "max"})}), 2);
    ASSERT_TRUE(positions.values[0].has_value());
    ASSERT_TRUE(positions.values[1].has_value());
}

TEST(GeoCommands, GeoAddRejectsOutOfRangeLongitude) {
    DataBase db;

    ExpectError(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"180.1", "0", "p"})}), "invalid longitude or latitude");
}

TEST(GeoCommands, GeoAddInvalidCoordinatesDoNotCreateKey) {
    DataBase db;

    ExpectError(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"999", "0", "p"})}), "invalid longitude or latitude");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "none");
}

TEST(GeoCommands, GeoAddPartiallyInvalidBatchDoesNotCreateKey) {
    DataBase db;

    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "ok", "999", "0", "bad"})}),
        "invalid longitude or latitude"
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "none");
}

TEST(GeoCommands, GeoAddPartiallyInvalidBatchKeepsExistingValueUnchanged) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "old"})}), 1);
    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"11", "11", "new", "999", "0", "bad"})}),
        "invalid longitude or latitude"
    );
    ExpectGeoPositions(GeoPosHandler::Handle(GeoPosQuery{db, "geo", Args({"old"})}), 1);
    ExpectArray(GeoSearchHandler::Handle(GeoSearchQuery{db, "geo", Args({"FROMLONLAT", "11", "11", "BYRADIUS", "1", "km"})}), {});
}

TEST(GeoCommands, GeoPosWrongTypeReturnsError) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(GeoPosHandler::Handle(GeoPosQuery{db, "plain", Args({"p"})}), "wrong type");
}

TEST(GeoCommands, GeoDistMissingKeyReturnsNil) {
    DataBase db;

    ExpectNil(GeoDistHandler::Handle(GeoDistQuery{db, "missing", "a", "b", "m"}));
}

TEST(GeoCommands, GeoDistMissingOneMemberReturnsNil) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectNil(GeoDistHandler::Handle(GeoDistQuery{db, "geo", "a", "b", "m"}));
}

TEST(GeoCommands, GeoDistUnitsAreCaseInsensitive) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a", "11", "11", "b"})}), 2);
    ExpectDistanceMetersNear(GeoDistHandler::Handle(GeoDistQuery{db, "geo", "a", "b", "KM"}), 155940.8917, 500.0, 1000.0);
}

TEST(GeoCommands, GeoSearchMissingKeyReturnsEmptyArray) {
    DataBase db;

    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "missing", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}),
        {}
    );
}

TEST(GeoCommands, GeoSearchWithZeroRadiusFindsExactCenterMember) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a", "11", "11", "b"})}), 2);
    ExpectArray(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "geo", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "0", "km"})}),
        {"a"}
    );
}

TEST(GeoCommands, GeoSearchCountLargerThanMatchesReturnsAllMatches) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a", "11", "11", "b"})}), 2);
    ExpectArrayUnordered(
        GeoSearchHandler::Handle(GeoSearchQuery{db, "geo", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "200", "km", "COUNT", "10"})}),
        {"a", "b"}
    );
}

TEST(GeoCommands, GeoSearchStoreMissingSourceReturnsZeroAndDoesNotCreateDestination) {
    DataBase db;

    ExpectInteger(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "dest", "missing", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}),
        0
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "dest"}), "none");
}

TEST(GeoCommands, GeoSearchStoreWrongTypeSourceReturnsError) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "dest", "plain", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}),
        "wrong type"
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "dest"}), "none");
}

TEST(GeoCommands, GeoSearchStoreWrongTypeDestinationReturnsErrorWithoutChangingDestination) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "dest", "value"}));
    ExpectError(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "dest", "geo", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}),
        "wrong type"
    );
    ExpectString(GetHandler::Handle(GetQuery{db, "dest"}), "value");
}

TEST(GeoCommands, GeoSearchStoreWrongTypeDestinationWinsOverMaxMemoryLimit) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "dest", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "dest", "geo", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}),
        "wrong type"
    );
    ExpectString(GetHandler::Handle(GetQuery{db, "dest"}), "value");
}

TEST(GeoCommands, GeoSearchStoreWithNoMatchesCreatesEmptyGeoDestination) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectInteger(
        GeoSearchStoreHandler::Handle(GeoSearchStoreCommand{db, "dest", "geo", Args({"FROMLONLAT", "0", "0", "BYRADIUS", "1", "km"})}),
        0
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "dest"}), "geo");
    ExpectArray(GeoSearchHandler::Handle(GeoSearchQuery{db, "dest", Args({"FROMLONLAT", "10", "10", "BYRADIUS", "1", "km"})}), {});
}

TEST(GeoCommands, SetCommandOverwritesGeoValue) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "geo", "plain"}));
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "string");
    ExpectString(GetHandler::Handle(GetQuery{db, "geo"}), "plain");
}

TEST(GeoCommands, DelRemovesGeoKey) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"geo"})}), 1);
    ExpectGeoPositions(GeoPosHandler::Handle(GeoPosQuery{db, "geo", Args({"a"})}), 1);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "none");
}

TEST(GeoEquivalenceClasses, CoordinatesCoverInsideBoundaryAndOutsideClasses) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({
        "-180", "-85.05112878", "min",
        "180", "85.05112878", "max"
    })}), 2);
    ExpectError(GeoAddHandler::Handle(GeoAddCommand{db, "too_west", Args({"-180.1", "0", "p"})}), "invalid longitude or latitude");
    ExpectError(GeoAddHandler::Handle(GeoAddCommand{db, "too_north", Args({"0", "85.05112879", "p"})}), "invalid longitude or latitude");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "too_west"}), "none");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "too_north"}), "none");
}

TEST(GeoEquivalenceClasses, GeoPositionSeparatesKnownUnknownAndMissingKeyMembers) {
    DataBase db;
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "20", "known"})}), 1);
    auto known_and_unknown = ExpectGeoPositions(GeoPosHandler::Handle(GeoPosQuery{db, "geo", Args({"known", "unknown"})}), 2);
    ASSERT_TRUE(known_and_unknown.values[0].has_value());
    EXPECT_FALSE(known_and_unknown.values[1].has_value());
    auto missing = ExpectGeoPositions(GeoPosHandler::Handle(GeoPosQuery{db, "missing", Args({"known"})}), 1);
    EXPECT_FALSE(missing.values[0].has_value());
}
