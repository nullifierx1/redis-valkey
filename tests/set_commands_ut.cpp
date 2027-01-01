#include "result_test_utils.hpp"

#include <database/database.hpp>

#include <gtest/gtest.h>

#include <vector>

TEST(SetCommands, AddMembersKeepsOnlyUniqueValues) {
    DataBase db;
    auto values = Args({"one", "two", "one"});

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "numbers", values}), 2);
    ExpectInteger(SCardHandler::Handle(SCardQuery{db, "numbers"}), 2);
    ExpectInteger(SIsMemberHandler::Handle(SIsMemberQuery{db, "numbers", "one"}), 1);
    ExpectInteger(SIsMemberHandler::Handle(SIsMemberQuery{db, "numbers", "missing"}), 0);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "numbers"}), {"one", "two"});
}

TEST(SetCommands, RemoveAndMoveMembers) {
    DataBase db;
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "source", Args({"a", "b"})}), 2);

    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "source", Args({"missing", "a"})}), 1);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "source"}), {"b"});

    ExpectInteger(SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "b"}), 1);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "source"}), {});
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "destination"}), {"b"});
}

TEST(SetCommands, UnionDifferenceAndIntersection) {
    DataBase db;
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "first", Args({"a", "b", "c"})}), 3);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "second", Args({"b", "c", "d"})}), 3);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "third", Args({"c", "d", "e"})}), 3);

    ExpectArray(SUnionHandler::Handle(SUnionQuery{db, Args({"first", "second", "third"})}), {"a", "b", "c", "d", "e"});
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "first", Args({"second"})}), {"a"});
    ExpectArray(SInterHandler::Handle(SInterQuery{db, "first", Args({"second", "third"})}), {"c"});
}

TEST(SetCommands, IntersectionWithMissingSetIsEmpty) {
    DataBase db;
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "first", Args({"a", "b"})}), 2);

    ExpectArray(SInterHandler::Handle(SInterQuery{db, "first", Args({"missing"})}), {});
}

TEST(SetCommands, MoveDoesNotCreateDestinationWhenSourceMissing) {
    DataBase db;

    ExpectInteger(SMoveHandler::Handle(SMoveCommand{db, "missing", "destination", "member"}), 0);
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"destination"})}), 0);
}

TEST(SetCommands, MissingKeyAndWrongTypeResultsMatchCommandFamily) {
    DataBase db;

    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "missing"}), {});
    ExpectInteger(SCardHandler::Handle(SCardQuery{db, "missing"}), 0);
    ExpectInteger(SIsMemberHandler::Handle(SIsMemberQuery{db, "missing", "value"}), 0);
    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "missing", Args({"value"})}), 0);

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(SAddHandler::Handle(SAddCommand{db, "plain", Args({"x"})}), "wrong type");
    ExpectError(SMembersHandler::Handle(SMembersQuery{db, "plain"}), "wrong type");
}

TEST(SetCommands, AddWrongTypeWinsOverMaxMemoryLimit) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(SAddHandler::Handle(SAddCommand{db, "plain", Args({"x"})}), "wrong type");
    ExpectString(GetHandler::Handle(GetQuery{db, "plain"}), "value");
}

TEST(SetCommands, MoveOomDoesNotCreateDestinationOrRemoveSourceMember) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "source", Args({"a"})}), 1);
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(
        SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "a"}),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "source"}), {"a"});
    ExpectString(TypeHandler::Handle(TypeQuery{db, "destination"}), "none");
}

TEST(SetCommands, AddEmptyMemberAndDuplicateEmptyMember) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", std::vector<std::string>{"", ""}}), 1);
    ExpectInteger(SCardHandler::Handle(SCardQuery{db, "set"}), 1);
    ExpectInteger(SIsMemberHandler::Handle(SIsMemberQuery{db, "set", ""}), 1);
}

TEST(SetCommands, RemoveMultipleExistingMembers) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a", "b", "c"})}), 3);
    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "set", Args({"a", "c"})}), 2);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "set"}), {"b"});
}

TEST(SetCommands, RemovingLastMemberDeletesKey) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "set", Args({"a"})}), 1);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "none");
}

TEST(SetCommands, SmembersReturnsSortedOrderFromStdSet) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"c", "a", "b"})}), 3);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "set"}), {"a", "b", "c"});
}

TEST(SetCommands, SunionIgnoresMissingKeys) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectArray(SUnionHandler::Handle(SUnionQuery{db, Args({"missing", "set"})}), {"a"});
}

TEST(SetCommands, SunionOfOnlyMissingKeysIsEmpty) {
    DataBase db;

    ExpectArray(SUnionHandler::Handle(SUnionQuery{db, Args({"a", "b"})}), {});
}

TEST(SetCommands, SdiffIgnoresMissingKeys) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a", "b"})}), 2);
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "set", Args({"missing"})}), {"a", "b"});
}

TEST(SetCommands, SdiffWithMultipleSetsRemovesAllMatches) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "first", Args({"a", "b", "c", "d"})}), 4);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "second", Args({"b"})}), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "third", Args({"c", "d"})}), 2);
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "first", Args({"second", "third"})}), {"a"});
}

TEST(SetCommands, SinterWithNoOtherKeysReturnsOriginalSet) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"b", "a"})}), 2);
    ExpectArray(SInterHandler::Handle(SInterQuery{db, "set", {}}), {"a", "b"});
}

TEST(SetCommands, SdiffWithNoOtherKeysReturnsOriginalSet) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"b", "a"})}), 2);
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "set", {}}), {"a", "b"});
}

TEST(SetCommands, SmoveToExistingDestinationKeepsUniqueMembers) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "source", Args({"a"})}), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "destination", Args({"a"})}), 1);
    ExpectInteger(SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "a"}), 1);
    EXPECT_EQ(db.ReadItem("source"), nullptr);
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "source"}), {});
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "destination"}), {"a"});
}

TEST(SetCommands, SmoveMissingMemberDoesNotCreateDestination) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "source", Args({"a"})}), 1);
    ExpectInteger(SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "missing"}), 0);
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"destination"})}), 0);
}

TEST(SetCommands, SmoveWrongTypeSourceDoesNotCreateDestination) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "source", "value"}));
    ExpectError(SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "value"}), "wrong type");
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"destination"})}), 0);
}

TEST(SetCommands, SmoveWrongTypeDestinationDoesNotRemoveSourceMember) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "source", Args({"a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "destination", "value"}));
    ExpectError(SMoveHandler::Handle(SMoveCommand{db, "source", "destination", "a"}), "wrong type");
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "source"}), {"a"});
}

TEST(SetCommands, SetOperationsRejectListValues) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectError(SAddHandler::Handle(SAddCommand{db, "list", Args({"y"})}), "wrong type");
    ExpectError(SMembersHandler::Handle(SMembersQuery{db, "list"}), "wrong type");
    ExpectError(SCardHandler::Handle(SCardQuery{db, "list"}), "wrong type");
    ExpectError(SIsMemberHandler::Handle(SIsMemberQuery{db, "list", "x"}), "wrong type");
    ExpectError(SRemHandler::Handle(SRemCommand{db, "list", Args({"x"})}), "wrong type");
}

TEST(SetCommands, SetOperationsRejectGeoValues) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);
    ExpectError(SAddHandler::Handle(SAddCommand{db, "geo", Args({"x"})}), "wrong type");
    ExpectError(SMembersHandler::Handle(SMembersQuery{db, "geo"}), "wrong type");
}

TEST(SetCommands, UnionIntersectionDifferenceRejectWrongTypeOperands) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));

    ExpectError(SUnionHandler::Handle(SUnionQuery{db, Args({"set", "plain"})}), "wrong type");
    ExpectError(SInterHandler::Handle(SInterQuery{db, "set", Args({"plain"})}), "wrong type");
    ExpectError(SDiffHandler::Handle(SDiffQuery{db, "set", Args({"plain"})}), "wrong type");
}

TEST(SetCommands, DelRemovesSetKey) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"set"})}), 1);
    ExpectInteger(SCardHandler::Handle(SCardQuery{db, "set"}), 0);
}

TEST(SetCommands, SetCommandOverwritesSetValue) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectDone(SetHandler::Handle(SetCommand{db, "set", "plain"}));
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "string");
    ExpectString(GetHandler::Handle(GetQuery{db, "set"}), "plain");
}

TEST(SetEquivalenceClasses, AddDuplicateRemoveMissingAndRemoveLast) {
    DataBase db;
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "members", Args({"a", "a", "b"})}), 2);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "members", Args({"a"})}), 0);
    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "members", Args({"missing", "a", "a"})}), 1);
    ExpectInteger(SCardHandler::Handle(SCardQuery{db, "members"}), 1);
    ExpectInteger(SRemHandler::Handle(SRemCommand{db, "members", Args({"b"})}), 1);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "members"}), "none");
    ExpectArray(SMembersHandler::Handle(SMembersQuery{db, "members"}), {});
}

TEST(SetEquivalenceClasses, SetAlgebraCoversEmptySingleAndOverlappingOperands) {
    DataBase db;
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "left", Args({"a", "b"})}), 2);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "right", Args({"b", "c"})}), 2);
    ExpectArray(SUnionHandler::Handle(SUnionQuery{db, Args({"left"})}), {"a", "b"});
    ExpectArray(SUnionHandler::Handle(SUnionQuery{db, Args({"missing", "missing2"})}), {});
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "left", Args({})}), {"a", "b"});
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "left", Args({"right"})}), {"a"});
    ExpectArray(SDiffHandler::Handle(SDiffQuery{db, "missing", Args({"right"})}), {});
    ExpectArray(SInterHandler::Handle(SInterQuery{db, "left", Args({})}), {"a", "b"});
    ExpectArray(SInterHandler::Handle(SInterQuery{db, "left", Args({"right"})}), {"b"});
    ExpectArray(SInterHandler::Handle(SInterQuery{db, "left", Args({"missing"})}), {});
}
