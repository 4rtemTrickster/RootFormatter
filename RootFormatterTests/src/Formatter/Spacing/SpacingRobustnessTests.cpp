#include <gtest/gtest.h>

#include <string>

#include "Formatter/Formatter.h"
#include "FormatterTestSupport.h"
#include "TestSettings.h"

/// A malformed source with its case name: parameterized robustness checks.
struct SpacingMalformedInputCase
{
    test_case_name name;
    std::string source;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(SpacingMalformedInputCase)

TEST(FormatterSpacingRobustnessTest, MalformedInputDoesNotThrow)
{
    Formatter formatter(TestSettings::make
    ({
          .around_operators = true
        , .after_comma = true
        , .before_keyword_parens = true
        , .inside_parentheses = true
        , .inside_empty_parentheses = true
        , .inside_braces = true
        , .inside_empty_braces = true
        , .inside_angle_brackets = true
        , .inside_empty_angle_brackets = true
        , .before_angle_brackets = true
    }));

    EXPECT_NO_THROW((void)formatter.format(R"(struct { if (x { int a=1+; )"));
}

class FormatterSpacingMalformedInputTest : public ::testing::TestWithParam<SpacingMalformedInputCase> {};

TEST_P(FormatterSpacingMalformedInputTest, FormattingIsStable)
{
    Formatter formatter(TestSettings::make
    ({
          .around_operators = true
        , .after_comma = true
        , .before_keyword_parens = true
        , .inside_parentheses = true
        , .inside_empty_parentheses = true
        , .inside_braces = true
        , .inside_empty_braces = true
        , .inside_angle_brackets = true
        , .inside_empty_angle_brackets = true
        , .before_angle_brackets = true
    }));

    const std::string once = formatter.format(GetParam().source);

    EXPECT_EQ(once, formatter.format(once)) << once;
}

INSTANTIATE_TEST_SUITE_P(MalformedInputs, FormatterSpacingMalformedInputTest, ::testing::Values
(
      SpacingMalformedInputCase{test_case_name("UnclosedBracesAndParens"), "struct { if (x { int a=1+; "}
    , SpacingMalformedInputCase{test_case_name("MissingCloseParenAfterNested"), "f((a);"}
    , SpacingMalformedInputCase{test_case_name("MissingCloseParenAfterSemicolon"), "f(;"}
    , SpacingMalformedInputCase{test_case_name("AdjacentMismatchedBrackets"), "f(){)"}
    , SpacingMalformedInputCase{test_case_name("AdjacentMismatchedBracketsReversed"), "f(}{"}
    , SpacingMalformedInputCase{test_case_name("UnclosedTemplateParameterList"), "template <typename T"}
    , SpacingMalformedInputCase{test_case_name("UnclosedTemplateArgumentList"), "std::vector < v;"}
),
::testing::PrintToStringParamName());

TEST(FormatterSpacingLargeInputTest, FormatsManyLines)
{
    std::string source;
    for (int i = 0; i < 5000; ++i)
    {
        source += "int x" + std::to_string(i) + "=1+2;\n";
    }

    Formatter formatter(TestSettings::make({.around_operators = true}));

    const std::string formatted = formatter.format(source);

    EXPECT_NE(formatted.find("int x0 = 1 + 2;"), std::string::npos);
    EXPECT_NE(formatted.find("int x4999 = 1 + 2;"), std::string::npos);
    EXPECT_EQ(formatter.format(formatted), formatted);
}
