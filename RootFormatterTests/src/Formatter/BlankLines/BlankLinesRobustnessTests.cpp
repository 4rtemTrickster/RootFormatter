#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterBlankLinesRobustnessTest : public FormatterTestBase {};

TEST_F(FormatterBlankLinesRobustnessTest, EmptyInputStaysEmpty)
{
    EXPECT_EQ("", format_source(""));
}

TEST_F(FormatterBlankLinesRobustnessTest, WhitespaceOnlyInputDoesNotThrow)
{
    const std::string input = "\n\n  \n\n";
    std::string once;
    EXPECT_NO_THROW(once = format_source(input));
    EXPECT_EQ(once, format_source(once));
    EXPECT_EQ(strip_whitespace(input), strip_whitespace(once));
}

TEST_F(FormatterBlankLinesRobustnessTest, UnbalancedBracesDoNotThrow)
{
    const std::string input = R"(void f() {


    g();
int h() {

}
)";
    std::string formatted;
    EXPECT_NO_THROW(formatted = format_source(input));
    EXPECT_EQ(strip_whitespace(input), strip_whitespace(formatted));
}

TEST_F(FormatterBlankLinesRobustnessTest, CommentsOnlyKeepTheirBlankLines)
{
    expect_formatting
    (
          R"(// a


// b
)"
        , R"(// a


// b
)"
    );
}

TEST_F(FormatterBlankLinesRobustnessTest, RemovesBlankLinesInsideBracesWithCrlf)
{
    expect_formatting
    (
          make_active()
        , "void f()\r\n{\r\n\r\n    g();\r\n\r\n}\r\n"
        , "void f()\r\n{\r\n    g();\r\n}\r\n"
    );
}

TEST_F(FormatterBlankLinesRobustnessTest, KeepsCrlfBlankLineWithConfiguredCount)
{
    expect_formatting
    (
          make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , "int a;\r\n\r\nint b;\r\n"
        , "int a;\r\n\r\nint b;\r\n"
    );
}

TEST_F(FormatterBlankLinesRobustnessTest, MillionBlankLinesAreClampedQuickly)
{
    constexpr int BLANK_LINES = 1000000;
    constexpr long long TIME_BUDGET_MS = 15000;

    std::string input = R"(void f()
{
}
)";
    input.append(BLANK_LINES, '\n');
    input += R"(void g()
{
}
)";

    std::string formatted;
    const auto start = std::chrono::steady_clock::now();
    EXPECT_NO_THROW(formatted = format_source(input));
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    EXPECT_LT(elapsed_ms, TIME_BUDGET_MS);
    EXPECT_EQ(R"(void f()
{
}

void g()
{
}
)", formatted);
}
