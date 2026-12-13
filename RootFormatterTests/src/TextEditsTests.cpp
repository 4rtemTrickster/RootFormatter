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

    // Вторая правка пересекается с первой: она пропускается, а не портит вывод.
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

    // Конец одной правки совпадает с началом следующей: обе применяются.
    const std::string result = TextEdits::Apply(source, {{1, 2, "X"}, {2, 3, "Y"}});

    EXPECT_EQ(result, "aXY");
}
