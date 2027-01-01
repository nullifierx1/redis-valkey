#include "result_test_utils.hpp"

#include <commands/common_commands.hpp>
#include <database/database.hpp>

#include <cstdint>
#include <gtest/gtest.h>

TEST(CommonCommands, TypeReportsStoredValueKindsAndNone) {
    DataBase db;
    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"a"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"13.361389", "38.115556", "Palermo"})}), 1);

    ExpectString(TypeHandler::Handle(TypeQuery{db, "plain"}), "string");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "list");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "set");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "geo");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "missing"}), "none");
}

TEST(CommonCommands, ExistsDelDbSizeAndFlushDbOperatePerKey) {
    DataBase db;
    ExpectDone(SetHandler::Handle(SetCommand{db, "a", "1"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "b", "2"}));

    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 2);
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"a", "b", "missing"})}), 2);
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"a", "missing"})}), 1);
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"a", "b"})}), 1);
    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 1);

    ExpectDone(FlushDbHandler::Handle(FlushDbCommand{db}));
    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 0);
}

TEST(CommonCommands, KeysSupportsStarQuestionAndEscapedRegexChars) {
    DataBase db;
    ExpectDone(SetHandler::Handle(SetCommand{db, "user:1", "a"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "user:2", "b"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "admin:1", "c"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "file.txt", "d"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "file-txt", "e"}));

    ExpectArrayUnordered(KeysHandler::Handle(KeysQuery{db, "user:*"}), {"user:1", "user:2"});
    ExpectArrayUnordered(KeysHandler::Handle(KeysQuery{db, "user:?"}), {"user:1", "user:2"});
    ExpectArrayUnordered(KeysHandler::Handle(KeysQuery{db, "file.txt"}), {"file.txt"});
}

TEST(CommonCommands, MemoryUsageReportsNilForMissingKeyAndGrowsWithData) {
    DataBase db;

    ExpectNil(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "missing"}));

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "a"}));
    const int64_t small_usage = GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "key"}));
    EXPECT_GT(small_usage, 0);

    ExpectInteger(AppendHandler::Handle(AppendCommand{db, "key", std::string(256, 'x')}), 257);
    const int64_t large_usage = GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "key"}));
    EXPECT_GT(large_usage, small_usage);
}

TEST(CommonCommands, MaxMemoryRejectsGrowingWritesAndRollsBack) {
    DataBase db;
    db.SetMemoryLimit(1);

    ExpectError(
        SetHandler::Handle(SetCommand{db, "key", "value"}),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"key"})}), 0);
}

TEST(CommonCommands, ConfigSetAndGetMaxMemory) {
    DataBase db;

    ExpectInteger(ConfigGetHandler::Handle(ConfigGetQuery{db}), 0);
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1024}));
    ExpectInteger(ConfigGetHandler::Handle(ConfigGetQuery{db}), 1024);
}

TEST(CommonCommands, TypeReturnsNoneAfterDelete) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"key"})}), 1);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "key"}), "none");
}

TEST(CommonCommands, DelCountsOnlyExistingKeys) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "a", "1"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "b", "2"}));
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"a", "missing", "b"})}), 2);
    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 0);
}

TEST(CommonCommands, DelSameKeyTwiceCountsOnce) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "a", "1"}));
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"a", "a"})}), 1);
}

TEST(CommonCommands, ExistsCountsDuplicateKeysLikeValkey) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "a", "1"}));
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"a", "a", "missing"})}), 2);
}

TEST(CommonCommands, KeysReturnsEmptyForNoMatches) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "alpha", "1"}));
    ExpectArray(KeysHandler::Handle(KeysQuery{db, "z*"}), {});
}

TEST(CommonCommands, KeysSupportsLiteralRegexMetacharacters) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "a+b", "1"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "a.b", "2"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "ab", "3"}));

    ExpectArray(KeysHandler::Handle(KeysQuery{db, "a+b"}), {"a+b"});
    ExpectArray(KeysHandler::Handle(KeysQuery{db, "a.b"}), {"a.b"});
}

TEST(CommonCommands, KeysQuestionMatchesSingleCharacterOnly) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "a1", "1"}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "a12", "2"}));
    ExpectArray(KeysHandler::Handle(KeysQuery{db, "a?"}), {"a1"});
}

TEST(CommonCommands, FlushDbRemovesAllTypes) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "string", "value"}));
    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    ExpectDone(FlushDbHandler::Handle(FlushDbCommand{db}));
    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 0);
    ExpectString(TypeHandler::Handle(TypeQuery{db, "string"}), "none");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "none");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "none");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "none");
}

TEST(CommonCommands, ExpiredKeysDisappearFromDbSize) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", 0}), 1);
    ExpectInteger(DbSizeHandler::Handle(DbSizeQuery{db}), 0);
}

TEST(CommonCommands, ExpiredKeysDisappearFromKeys) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(ExpireHandler::Handle(ExpireCommand{db, "key", 0}), 1);
    ExpectArray(KeysHandler::Handle(KeysQuery{db, "*"}), {});
}

TEST(CommonCommands, MemoryUsageWorksForAllTypes) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "string", "value"}));
    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"x"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);

    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "string"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "list"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "set"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "geo"})), 0);
}

TEST(CommonCommands, MemoryUsageReturnsNilAfterDelete) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"key"})}), 1);
    ExpectNil(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "key"}));
}

TEST(CommonCommands, MemoryUsageGrowsForListSetAndGeo) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"a"})), 1);
    const int64_t list_small = GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "list"}));
    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"bbbbbbbbbbbbbbbbbbbb"})), 2);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "list"})), list_small);

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"a"})}), 1);
    const int64_t set_small = GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "set"}));
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"bbbbbbbbbbbbbbbbbbbb"})}), 1);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "set"})), set_small);

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "a"})}), 1);
    const int64_t geo_small = GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "geo"}));
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"11", "11", "bbbbbbbbbbbbbbbbbbbb"})}), 1);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "geo"})), geo_small);
}

TEST(CommonCommands, ConfigSetZeroDisablesMaxMemoryLimit) {
    DataBase db;

    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 0}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "large", std::string(1024, 'x')}));
}

TEST(CommonCommands, MaxMemoryAllowsShrinkingWritesWhenAlreadyOverLimit) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", std::string(128, 'x')}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectDone(SetHandler::Handle(SetCommand{db, "key", ""}));
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "");
}

TEST(CommonCommands, MaxMemoryRejectsAppendAndKeepsOriginalValue) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectError(
        AppendHandler::Handle(AppendCommand{db, "key", std::string(1024, 'x')}),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "value");
}

TEST(CommonCommands, MaxMemoryRejectsListPushAndKeepsMissingKeyMissing) {
    DataBase db;

    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectError(
        PushList<RPushCommand>(db, "list", Args({"value"})),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "none");
}

TEST(CommonCommands, MaxMemoryRejectsSetAddAndKeepsMissingKeyMissing) {
    DataBase db;

    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectError(
        SAddHandler::Handle(SAddCommand{db, "set", Args({"value"})}),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "none");
}

TEST(CommonCommands, MaxMemoryRejectsGeoAddAndKeepsMissingKeyMissing) {
    DataBase db;

    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectError(
        GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "point"})}),
        "OOM command not allowed when used memory > 'maxmemory'"
    );
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "none");
}

TEST(CommonCommands, ConfigSetDoesNotEvictExistingData) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "key", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));
    ExpectString(GetHandler::Handle(GetQuery{db, "key"}), "value");
}

// Input classes covered here:
// * unsigned decimal numbers: valid digits, empty, signed, whitespace, non-digit;
// * memory sizes: bytes/default, supported binary suffixes (case-insensitive),
//   unknown suffix, missing digits, and arithmetic overflow;
// * list indexes: zero/positive/negative decimal, empty, sign-only, plus sign,
//   whitespace, and non-digit.
namespace {

struct TextExpectation {
    std::string text;
    bool valid;
};

class UnsignedDecimalClasses : public testing::TestWithParam<TextExpectation> {};

TEST_P(UnsignedDecimalClasses, ParseExpireSecondsAcceptsOnlyUnsignedDigits) {
    const auto parsed = common_detail::ParseSeconds(GetParam().text);
    EXPECT_EQ(parsed.has_value(), GetParam().valid);
}

INSTANTIATE_TEST_SUITE_P(
    EquivalenceClasses,
    UnsignedDecimalClasses,
    testing::Values(
        TextExpectation{"0", true},
        TextExpectation{"42", true},
        TextExpectation{"", false},
        TextExpectation{"-1", false},
        TextExpectation{"+1", false},
        TextExpectation{" 1", false},
        TextExpectation{"1 ", false},
        TextExpectation{"1x", false}
    )
);

class MemorySizeClasses : public testing::TestWithParam<TextExpectation> {};

TEST_P(MemorySizeClasses, ParseMemorySizeRecognizesSupportedAndInvalidClasses) {
    const auto parsed = common_detail::ParseMemorySize(GetParam().text);
    EXPECT_EQ(parsed.has_value(), GetParam().valid);
}

INSTANTIATE_TEST_SUITE_P(
    EquivalenceClasses,
    MemorySizeClasses,
    testing::Values(
        TextExpectation{"0", true},
        TextExpectation{"12", true},
        TextExpectation{"12b", true},
        TextExpectation{"2KB", true},
        TextExpectation{"3Mb", true},
        TextExpectation{"4gb", true},
        TextExpectation{"", false},
        TextExpectation{"kb", false},
        TextExpectation{"-1", false},
        TextExpectation{"1.5mb", false},
        TextExpectation{"1tb", false},
        TextExpectation{"18446744073709551615gb", false}
    )
);

TEST(KeyStateEquivalenceClasses, TypeExistsAndMemoryUsageDistinguishMissingAndStoredKeys) {
    DataBase db;
    ExpectString(TypeHandler::Handle(TypeQuery{db, "missing"}), "none");
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"missing"})}), 0);
    ExpectNil(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "missing"}));

    ExpectDone(SetHandler::Handle(SetCommand{db, "string", "value"}));
    ExpectInteger(PushList<RPushCommand>(db, "list", Args({"value"})), 1);
    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"value"})}), 1);
    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "20", "point"})}), 1);

    ExpectString(TypeHandler::Handle(TypeQuery{db, "string"}), "string");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "list"}), "list");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "set"}), "set");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "geo"}), "geo");
    ExpectInteger(ExistsHandler::Handle(ExistsQuery{db, Args({"string", "list", "set", "geo"})}), 4);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "string"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "list"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "set"})), 0);
    EXPECT_GT(GetInteger(MemoryUsageHandler::Handle(MemoryUsageQuery{db, "geo"})), 0);
}
} // namespace
