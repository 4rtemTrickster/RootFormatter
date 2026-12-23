#include <gtest/gtest.h>

#include <algorithm>
#include <boost/range/algorithm/count.hpp>
#include <chrono>
#include <cstddef>
#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;

class FormatterLargeInputTest : public FormatterTestBase {};

TEST_F(FormatterLargeInputTest, LargeInputIsFormattedConsistently)
{
    constexpr int FUNCTION_COUNT = 500;

    std::string input;
    std::string expected;

    for (int i = 0; i < FUNCTION_COUNT; ++i)
    {
        const std::string index = std::to_string(i);
        input += "int f" + index + "() {\nreturn " + index + ";\n}\n";
        expected += "int f" + index + "() {\n    return " + index + ";\n}\n";
    }

    EXPECT_EQ(expected, format_source(input));
}

TEST_F(FormatterLargeInputTest, LargeInputFormatsInReasonableTime)
{
    constexpr int FUNCTION_COUNT = 3000;
    constexpr long long TIME_BUDGET_MS = 15000;

    std::string input;
    for (int i = 0; i < FUNCTION_COUNT; ++i)
    {
        const std::string index = std::to_string(i);
        input += "int f" + index + "() {\nreturn " + index + ";\n}\n";
    }

    const auto start = std::chrono::steady_clock::now();
    (void)format_source(input);
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    EXPECT_LT(elapsed_ms, TIME_BUDGET_MS);
}

TEST_F(FormatterLargeInputTest, ManySingleLineBlocksAreExpandedCorrectly)
{
    constexpr int FUNCTION_COUNT = 2000;

    std::string input;
    for (int i = 0; i < FUNCTION_COUNT; ++i)
    {
        const std::string index = std::to_string(i);
        input += "int f" + index + "() { return " + index + "; }\n";
    }

    Formatter formatter(make({.brace_style = BraceStyle::Attach, .single_line_brace_style = BraceStyle::Attach}));
    const std::string output = formatter.format(input);

    // Every single-line block is expanded into exactly three lines, with no " { ... } " remnants.
    EXPECT_EQ(std::string::npos, output.find("{ return "));
    EXPECT_EQ(static_cast<std::size_t>(FUNCTION_COUNT) * 3,
              static_cast<std::size_t>(boost::range::count(output, '\n')));

    EXPECT_EQ(output, formatter.format(output));
}
