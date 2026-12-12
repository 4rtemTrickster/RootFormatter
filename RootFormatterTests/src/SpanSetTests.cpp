#include <gtest/gtest.h>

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
