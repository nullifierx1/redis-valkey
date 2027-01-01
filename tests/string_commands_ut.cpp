#include "result_test_utils.hpp"

#include <database/database.hpp>

#include <gtest/gtest.h>

#include <cstdint>

TEST(StringCommands, SetGetAndOverwriteValue) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "name", "alice"}));
    ExpectString(GetHandler::Handle(GetQuery{db, "name"}), "alice");

    ExpectDone(SetHandler::Handle(SetCommand{db, "name", "bob"}));
    ExpectString(GetHandler::Handle(GetQuery{db, "name"}), "bob");
}

TEST(StringCommands, MissingKeyBehavesLikeValkeyForGetAndStrlen) {
    DataBase db;

    ExpectNil(GetHandler::Handle(GetQuery{db, "missing"}));
    ExpectInteger(StrLenHandler::Handle(StrLenQuery{db, "missing"}), 0);
}

TEST(StringCommands, AppendCreatesAndExtendsString) {
    DataBase db;

    ExpectInteger(AppendHandler::Handle(AppendCommand{db, "message", "hello"}), 5);
    ExpectInteger(AppendHandler::Handle(AppendCommand{db, "message", " world"}), 11);
    ExpectString(GetHandler::Handle(GetQuery{db, "message"}), "hello world");
    ExpectInteger(StrLenHandler::Handle(StrLenQuery{db, "message"}), 11);
}

TEST(StringCommands, ExpireAndTtlFollowValkeyStyleReturnCodesForStrings) {
    DataBase db;

    ExpectInteger(TtlHandler::Handle(TtlQuery{db, "missing"}), -2);
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "missing", 10}), 0);

    ExpectDone(SetHandler::Handle(SetCommand{db, "session", "token"}));
    ExpectInteger(TtlHandler::Handle(TtlQuery{db, "session"}), -1);
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "session", 10}), 1);

    const int64_t ttl = GetInteger(TtlHandler::Handle(TtlQuery{db, "session"}));
    EXPECT_GE(ttl, 0);
    EXPECT_LE(ttl, 10);
}

TEST(StringCommands, SetClearsTtlAndAppendPreservesTtl) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", 10}), 1);
    ExpectInteger(AppendHandler::Handle(AppendCommand{db, "key", "!"}), 6);
    EXPECT_NE(GetInteger(TtlHandler::Handle(TtlQuery{db, "key"})), -1);

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "new-value"}));
    ExpectInteger(TtlHandler::Handle(TtlQuery{db, "key"}), -1);
}

TEST(StringCommands, ExpireWithZeroSecondsDeletesStringImmediately) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "temporary", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "temporary", 0}), 1);
    ExpectNil(GetHandler::Handle(GetQuery{db, "temporary"}));
    ExpectInteger(TtlHandler::Handle(TtlQuery{db, "temporary"}), -2);
}

TEST(StringCommands, GetRejectsListSetAndGeoValues) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectError(GetHandler::Handle(GetQuery{db, "list"}), "wrong type");
    ExpectError(GetHandler::Handle(GetQuery{db, "set"}), "wrong type");
    ExpectError(GetHandler::Handle(GetQuery{db, "geo"}), "wrong type");
}

TEST(StringCommands, StrlenRejectsListSetAndGeoValues) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectError(StrLenHandler::Handle(StrLenQuery{db, "list"}), "wrong type");
    ExpectError(StrLenHandler::Handle(StrLenQuery{db, "set"}), "wrong type");
    ExpectError(StrLenHandler::Handle(StrLenQuery{db, "geo"}), "wrong type");
}

TEST(StringCommands, AppendRejectsListSetAndGeoValues) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectError(AppendHandler::Handle(AppendCommand{db, "list", "y"}), "wrong type");
    ExpectError(AppendHandler::Handle(AppendCommand{db, "set", "y"}), "wrong type");
    ExpectError(AppendHandler::Handle(AppendCommand{db, "geo", "y"}), "wrong type");
}

TEST(StringCommands, AppendWrongTypeWinsOverMaxMemoryLimit) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(AppendHandler::Handle(AppendCommand{db, "list", "y"}), "wrong type");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "list");
}

TEST(StringCommands, SetOverwritesListSetAndGeoValues) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectDone(SetHandler::Handle(SetCommand{db, "list", "plain"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "set", "plain"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "geo", "plain"}));

    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "string");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "string");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "string");
}

TEST(StringCommands, AppendEmptyStringDoesNotChangeValue) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(AppendHandler::Handle(AppendCommand{db, "key", ""}), 5);
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "value");
}

TEST(StringCommands, SetEmptyStringStoresZeroLengthValue) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", ""}));
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "");
    ExpectInteger(StrLenHandler::Handle(StrLenQuery{db, "key"}), 0);
}

TEST(StringCommands, SetCanStoreWhitespaceInsideValueWhenCalledDirectly) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "hello world"}));
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "hello world");
    ExpectInteger(StrLenHandler::Handle(StrLenQuery{db, "key"}), 11);
}

TEST(StringCommands, ExpireCanBeResetToLongerTtl) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", 1}), 1);
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", 20}), 1);

    const int64_t ttl = GetInteger(TtlHandler::Handle(TtlQuery{db, "key"}));
    EXPECT_GE(ttl, 0);
    EXPECT_LE(ttl, 20);
}

TEST(StringCommands, ExpireWorksForNonStringTypesToo) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "list", 10}), 1);
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "set", 10}), 1);
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "geo", 10}), 1);

    EXPECT_NE(GetInteger(TtlHandler::Handle(TtlQuery{db, "list"})), -1);
    EXPECT_NE(GetInteger(TtlHandler::Handle(TtlQuery{db, "set"})), -1);
    EXPECT_NE(GetInteger(TtlHandler::Handle(TtlQuery{db, "geo"})), -1);
}

TEST(StringCommands, NegativeExpireDeletesImmediatelyWhenCalledDirectly) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", -5}), 1);
    ExpectNil(GetHandler::Handle(GetQuery{db, "key"}));
    ExpectString(TypeHandler::Handle(TypeQuery{db, "key"}), "none");
}
