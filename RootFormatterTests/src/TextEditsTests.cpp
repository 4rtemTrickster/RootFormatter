#include <gtest/gtest.h>

#include <string>

#include "Formatter/TextEdits.h"

TEST(TextEditsTest, ApplySortsEditsByStart)
{
    const std::string source = "abcdef";

    const std::string result = TextEdits::Apply(source, {{4, 5, "E"}, {1, 2, "B"}});

    EXPECT_EQ(result, "aBcdEf");
}

TEST(TextEditsTest, ApplyInsertionAndReplacementAtSameStart)
{
    const std::string source = "ab";

    const std::string result = TextEdits::Apply(source, {{1, 1, "X"}, {1, 2, "Y"}});

    EXPECT_EQ(result, "aXY");
}

TEST(TextEditsTest, ApplySkipsOverlappingEdits)
{
    const std::string source = "abcdefghij";

    // The second edit overlaps the first: it is skipped instead of corrupting the output.
    const std::string result = TextEdits::Apply(source, {{5, 10, "X"}, {7, 8, "Y"}});

    EXPECT_EQ(result, "abcdeX");
}

TEST(TextEditsTest, ApplySkipsOutOfRangeEdits)
{
    const std::string source = "abc";

    const std::string result = TextEdits::Apply(source, {{2, 10, "X"}, {1, 0, "Y"}});

    EXPECT_EQ(result, "abc");
}

TEST(TextEditsTest, InsertNewlineDetectsNewline)
{
    EXPECT_FALSE(TextEdits::InsertsNewline({{0, 0, " "}}));
    EXPECT_TRUE(TextEdits::InsertsNewline({{0, 0, "\n"}}));
}

TEST(TextEditsTest, ApplyWithoutEditsReturnsSource)
{
    const std::string source = "abc";

    EXPECT_EQ(TextEdits::Apply(source, {}), source);
}

TEST(TextEditsTest, ApplyKeepsAdjacentEdits)
{
    const std::string source = "abc";

    // The end of one edit matches the start of the next: both are applied.
    const std::string result = TextEdits::Apply(source, {{1, 2, "X"}, {2, 3, "Y"}});

    EXPECT_EQ(result, "aXY");
}
