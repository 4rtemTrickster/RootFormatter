#include <gtest/gtest.h>

#include <stdexcept>

#include "TS/SpanSet.h"

TEST(SpanSetTest, EmptySpanDoesNotProduceNegativeCount)
{
    TS::SpanSet spans;
    spans.add({5, 5});
    spans.finalize();

    EXPECT_EQ(spans.count_containing(5), 0);
}

TEST(SpanSetTest, FinalizeIsIdempotent)
{
    TS::SpanSet spans;
    spans.add({1, 3});
    spans.finalize();
    spans.finalize();

    EXPECT_EQ(spans.count_containing(2), 1);
    EXPECT_EQ(spans.count_covering(1), 1);
    EXPECT_TRUE(spans.ends_at(3));
}

TEST(SpanSetTest, ContainsStartInWorksBeforeFinalize)
{
    TS::SpanSet spans;
    spans.add({1, 5});

    EXPECT_TRUE(spans.contains_start_in(0, 3));
    EXPECT_FALSE(spans.contains_start_in(2, 5));
}

TEST(SpanSetTest, ContainsStartInWorksAfterFinalize)
{
    TS::SpanSet spans;
    spans.add({1, 5});
    spans.add({10, 12});
    spans.finalize();

    EXPECT_TRUE(spans.contains_start_in(0, 3));
    EXPECT_FALSE(spans.contains_start_in(2, 5));
    EXPECT_TRUE(spans.contains_start_in(9, 11));
    EXPECT_FALSE(spans.contains_start_in(12, 20));
}

TEST(SpanSetTest, CountCoveringIncludesSpanStart)
{
    TS::SpanSet spans;
    spans.add({2, 4});
    spans.finalize();

    EXPECT_EQ(spans.count_containing(2), 0);
    EXPECT_EQ(spans.count_covering(2), 1);
    EXPECT_EQ(spans.count_covering(4), 0);
}

TEST(SpanSetTest, FindCoveringReturnsTheSpanAtPosition)
{
    TS::SpanSet spans;
    spans.add({10, 12});
    spans.add({1, 5});
    spans.finalize();

    const std::optional<TS::ByteSpan> at_start = spans.find_covering(1);
    ASSERT_TRUE(at_start.has_value());
    EXPECT_EQ(at_start->start, 1u);
    EXPECT_EQ(at_start->end, 5u);

    const std::optional<TS::ByteSpan> inside = spans.find_covering(3);
    ASSERT_TRUE(inside.has_value());
    EXPECT_EQ(inside->start, 1u);
    EXPECT_EQ(inside->end, 5u);

    const std::optional<TS::ByteSpan> second = spans.find_covering(11);
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(second->start, 10u);
    EXPECT_EQ(second->end, 12u);

    EXPECT_FALSE(spans.find_covering(0).has_value());
    EXPECT_FALSE(spans.find_covering(5).has_value());
    EXPECT_FALSE(spans.find_covering(12).has_value());
}

TEST(SpanSetTest, FindCoveringWorksBeforeFinalize)
{
    TS::SpanSet spans;
    spans.add({2, 6});

    const std::optional<TS::ByteSpan> inside = spans.find_covering(4);
    ASSERT_TRUE(inside.has_value());
    EXPECT_EQ(inside->start, 2u);
    EXPECT_EQ(inside->end, 6u);

    EXPECT_FALSE(spans.find_covering(6).has_value());
}

TEST(SpanSetTest, FindCoveringReturnsInnermostSpanConsistently)
{
    TS::SpanSet spans;
    spans.add({1, 5});
    spans.add({2, 4});

    const std::optional<TS::ByteSpan> before = spans.find_covering(3);
    ASSERT_TRUE(before.has_value());
    EXPECT_EQ(before->start, 2u);
    EXPECT_EQ(before->end, 4u);

    spans.finalize();

    const std::optional<TS::ByteSpan> after = spans.find_covering(3);
    ASSERT_TRUE(after.has_value());
    EXPECT_EQ(after->start, 2u);
    EXPECT_EQ(after->end, 4u);

    // The inner span is behind: the outer covering span is still found.
    const std::optional<TS::ByteSpan> outer = spans.find_covering(4);
    ASSERT_TRUE(outer.has_value());
    EXPECT_EQ(outer->start, 1u);
    EXPECT_EQ(outer->end, 5u);
}

TEST(SpanSetTest, AddAfterFinalizeThrows)
{
    TS::SpanSet spans;
    spans.add({1, 3});
    spans.finalize();

    EXPECT_THROW(spans.add({5, 7}), std::logic_error);
}
