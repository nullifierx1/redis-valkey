#include "result_test_utils.hpp"

#include <commands/list_commands.hpp>
#include <database/database.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <vector>

TEST(ListCommands, PushCommandsReturnLengthAndPreserveOrder) {
    DataBase db;

    auto left = Args({"a", "b"});
    auto right = Args({"c", "d"});

    ExpectInteger(PushList<LPushCommand>(db, "items", left), 2);
    ExpectInteger(PushList<RPushCommand>(db, "items", right), 4);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"b", "a", "c", "d"});
}

TEST(ListCommands, IndexSetAndInsertUseValkeyStyleIndexes) {
    DataBase db;
    auto values = Args({"one", "two", "three"});
    ExpectInteger(PushList<RPushCommand>(db, "items", values), 3);

    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", -1}), "three");
    ExpectNil(LIndexHandler::Handle(LIndexQuery{db, "items", 10}));

    ExpectDone(LSetHandler::Handle(LSetCommand{db, "items", 1, "TWO"}));
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "items", false, "TWO", "two-and-half"}), 4);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"one", "TWO", "two-and-half", "three"});
}

TEST(ListCommands, SetAndInsertReportErrorsForMissingIndexesAndPivots) {
    DataBase db;
    auto values = Args({"one", "two"});
    ExpectInteger(PushList<RPushCommand>(db, "items", values), 2);

    ExpectError(LSetHandler::Handle(LSetCommand{db, "items", 10, "ten"}), "index out of range");
    ExpectError(LSetHandler::Handle(LSetCommand{db, "missing", 0, "zero"}), "no such key");
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "items", true, "missing-pivot", "value"}), -1);
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "missing", true, "pivot", "value"}), 0);
}

TEST(ListCommands, PopOneAndManyRemoveValuesFromRequestedSide) {
    DataBase db;
    auto values = Args({"one", "two", "three"});
    ExpectInteger(PushList<RPushCommand>(db, "items", values), 3);

    ExpectString(LPopHandler::Handle(LPopCommand{db, "items", std::nullopt}), "one");
    ExpectArray(RPopHandler::Handle(RPopCommand{db, "items", 2}), {"three", "two"});
    ExpectInteger(ReadListLength(db, "items"), 0);
}

TEST(ListCommands, PopWithZeroCountReturnsEmptyArrayWithoutRemoving) {
    DataBase db;
    auto values = Args({"one", "two"});
    ExpectInteger(PushList<RPushCommand>(db, "items", values), 2);

    ExpectArray(LPopHandler::Handle(LPopCommand{db, "items", 0}), {});
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"one", "two"});
}

TEST(ListCommands, MissingKeyAndWrongTypeResultsAreIsolated) {
    DataBase db;

    ExpectInteger(ReadListLength(db, "missing"), 0);
    ExpectNil(LPopHandler::Handle(LPopCommand{db, "missing", std::nullopt}));
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "missing", 0, -1}), {});

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectError(ReadListLength(db, "plain"), "wrong type");
    ExpectError(PushList<RPushCommand>(db, "plain", Args({"x"})), "wrong type");
}

TEST(ListCommands, PushWrongTypeWinsOverMaxMemoryLimit) {
    DataBase db;

    ExpectDone(SetHandler::Handle(SetCommand{db, "plain", "value"}));
    ExpectDone(ConfigSetHandler::Handle(ConfigSetCommand{db, 1}));

    ExpectError(PushList<RPushCommand>(db, "plain", Args({"x"})), "wrong type");
    ExpectString(GetHandler::Handle(GetQuery{db, "plain"}), "value");
}

TEST(ListCommands, LpushPrependsEveryArgumentInInputOrder) {
    DataBase db;

    ExpectInteger(PushList<LPushCommand>(db, "items", Args({"one", "two", "three"})), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"three", "two", "one"});
}

TEST(ListCommands, RpushAppendsEveryArgumentInInputOrder) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"one", "two", "three"})), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"one", "two", "three"});
}

TEST(ListCommands, PushWithEmptyValueStoresEmptyString) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", std::vector<std::string>{""}), 1);
    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", 0}), "");
}

TEST(ListCommands, LindexSupportsNegativeIndexesAcrossList) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c"})), 3);
    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", -1}), "c");
    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", -2}), "b");
    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", -3}), "a");
    ExpectNil(LIndexHandler::Handle(LIndexQuery{db, "items", -4}));
}

TEST(ListCommands, LsetSupportsNegativeIndex) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c"})), 3);
    ExpectDone(LSetHandler::Handle(LSetCommand{db, "items", -1, "C"}));
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"a", "b", "C"});
}

TEST(ListCommands, LsetCanStoreEmptyString) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a"})), 1);
    ExpectDone(LSetHandler::Handle(LSetCommand{db, "items", 0, ""}));
    ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", 0}), "");
}

TEST(ListCommands, LinsertBeforePivotAtBeginning) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"b", "c"})), 2);
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "items", true, "b", "a"}), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"a", "b", "c"});
}

TEST(ListCommands, LinsertAfterPivotAtEnd) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b"})), 2);
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "items", false, "b", "c"}), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"a", "b", "c"});
}

TEST(ListCommands, LinsertUsesFirstMatchingPivot) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "b", "c"})), 4);
    ExpectInteger(LInsertHandler::Handle(LInsertCommand{db, "items", false, "b", "x"}), 5);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 0, -1}), {"a", "b", "x", "b", "c"});
}

TEST(ListCommands, LrangeSupportsPositiveInclusiveStop) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c", "d"})), 4);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 1, 2}), {"b", "c"});
}

TEST(ListCommands, LrangeSupportsNegativeBounds) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c", "d"})), 4);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", -3, -2}), {"b", "c"});
}

TEST(ListCommands, LrangeClampsOutOfRangeBounds) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c"})), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", -100, 100}), {"a", "b", "c"});
}

TEST(ListCommands, LrangeReturnsEmptyWhenStartAfterStop) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c"})), 3);
    ExpectArray(LRangeHandler::Handle(LRangeQuery{db, "items", 2, 1}), {});
}

TEST(ListCommands, PopCountGreaterThanLengthReturnsAllAndDeletesKey) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b"})), 2);
    ExpectArray(LPopHandler::Handle(LPopCommand{db, "items", 10}), {"a", "b"});
    ExpectString(TypeHandler::Handle(TypeQuery{db, "items"}), "none");
}

TEST(ListCommands, RpopCountGreaterThanLengthReturnsReversePopOrder) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b", "c"})), 3);
    ExpectArray(RPopHandler::Handle(RPopCommand{db, "items", 10}), {"c", "b", "a"});
    ExpectString(TypeHandler::Handle(TypeQuery{db, "items"}), "none");
}

TEST(ListCommands, PopLastElementDeletesKey) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a"})), 1);
    ExpectString(LPopHandler::Handle(LPopCommand{db, "items", std::nullopt}), "a");
    ExpectString(TypeHandler::Handle(TypeQuery{db, "items"}), "none");
}

TEST(ListCommands, ListOperationsRejectSetValues) {
    DataBase db;

    ExpectInteger(SAddHandler::Handle(SAddCommand{db, "set", Args({"x"})}), 1);
    ExpectError(ReadListLength(db, "set"), "wrong type");
    ExpectError(LIndexHandler::Handle(LIndexQuery{db, "set", 0}), "wrong type");
    ExpectError(LSetHandler::Handle(LSetCommand{db, "set", 0, "x"}), "wrong type");
    ExpectError(LPopHandler::Handle(LPopCommand{db, "set", std::nullopt}), "wrong type");
    ExpectError(LInsertHandler::Handle(LInsertCommand{db, "set", true, "x", "y"}), "wrong type");
    ExpectError(LRangeHandler::Handle(LRangeQuery{db, "set", 0, -1}), "wrong type");
}

TEST(ListCommands, ListOperationsRejectGeoValues) {
    DataBase db;

    ExpectInteger(GeoAddHandler::Handle(GeoAddCommand{db, "geo", Args({"10", "10", "p"})}), 1);
    ExpectError(PushList<RPushCommand>(db, "geo", Args({"x"})), "wrong type");
    ExpectError(LRangeHandler::Handle(LRangeQuery{db, "geo", 0, -1}), "wrong type");
}

TEST(ListCommands, SetCommandOverwritesListValue) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a", "b"})), 2);
    ExpectDone(SetHandler::Handle(SetCommand{db, "items", "plain"}));
    ExpectString(TypeHandler::Handle(TypeQuery{db, "items"}), "string");
    ExpectString(GetHandler::Handle(GetQuery{db, "items"}), "plain");
}

TEST(ListCommands, DelRemovesListKey) {
    DataBase db;

    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"a"})), 1);
    ExpectInteger(DelHandler::Handle(DelCommand{db, Args({"items"})}), 1);
    ExpectInteger(ReadListLength(db, "items"), 0);
}

struct TextExpectation {
    std::string text;
    bool valid;
};

class ListCountClasses : public testing::TestWithParam<TextExpectation> {};

TEST_P(ListCountClasses, ParseCountAcceptsUnsignedDecimalValues) {
    const auto parsed = list_detail::ParseCount(GetParam().text);
    EXPECT_EQ(parsed.has_value(), GetParam().valid);
}

INSTANTIATE_TEST_SUITE_P(
    EquivalenceClasses,
    ListCountClasses,
    testing::Values(
        TextExpectation{"0", true},
        TextExpectation{"17", true},
        TextExpectation{"", false},
        TextExpectation{"-1", false},
        TextExpectation{"+1", false},
        TextExpectation{" 1", false},
        TextExpectation{"1x", false}
    )
);

class ListIndexClasses : public testing::TestWithParam<TextExpectation> {};

TEST_P(ListIndexClasses, ParseIndexAcceptsSignedByMinusDecimalIndexes) {
    const auto parsed = list_detail::ParseIndex(GetParam().text);
    EXPECT_EQ(parsed.has_value(), GetParam().valid);
}

INSTANTIATE_TEST_SUITE_P(
    EquivalenceClasses,
    ListIndexClasses,
    testing::Values(
        TextExpectation{"0", true},
        TextExpectation{"17", true},
        TextExpectation{"-17", true},
        TextExpectation{"", false},
        TextExpectation{"-", false},
        TextExpectation{"+1", false},
        TextExpectation{" 1", false},
        TextExpectation{"1x", false}
    )
);

TEST(ListInsertPositionEquivalenceClasses, AcceptsUpperAndLowercaseOnly) {
    EXPECT_EQ(list_detail::ParseInsertPosition("BEFORE"), std::optional<bool>(true));
    EXPECT_EQ(list_detail::ParseInsertPosition("before"), std::optional<bool>(true));
    EXPECT_EQ(list_detail::ParseInsertPosition("AFTER"), std::optional<bool>(false));
    EXPECT_EQ(list_detail::ParseInsertPosition("after"), std::optional<bool>(false));
    EXPECT_FALSE(list_detail::ParseInsertPosition("Before").has_value());
    EXPECT_FALSE(list_detail::ParseInsertPosition("").has_value());
    EXPECT_FALSE(list_detail::ParseInsertPosition("MIDDLE").has_value());
}

struct ListIndexExpectation {
    int64_t index;
    std::optional<std::string> value;
};

class ListIndexBoundaryClasses : public testing::TestWithParam<ListIndexExpectation> {};

TEST_P(ListIndexBoundaryClasses, LindexDistinguishesValidAndOutOfRangeIndexes) {
    DataBase db;
    ExpectInteger(PushList<RPushCommand>(db, "items", Args({"first", "middle", "last"})), 3);
    if (GetParam().value.has_value()) {
        ExpectString(LIndexHandler::Handle(LIndexQuery{db, "items", GetParam().index}), *GetParam().value);
    } else {
        ExpectNil(LIndexHandler::Handle(LIndexQuery{db, "items", GetParam().index}));
    }
}

INSTANTIATE_TEST_SUITE_P(
    EquivalenceClasses,
    ListIndexBoundaryClasses,
    testing::Values(
        ListIndexExpectation{0, "first"},
        ListIndexExpectation{1, "middle"},
        ListIndexExpectation{2, "last"},
        ListIndexExpectation{-1, "last"},
        ListIndexExpectation{-3, "first"},
        ListIndexExpectation{3, std::nullopt},
        ListIndexExpectation{-4, std::nullopt}
    )
);
