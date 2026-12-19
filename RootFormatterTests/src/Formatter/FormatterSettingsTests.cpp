#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;

struct SettingsCase
{
    test_case_name name;
    Settings settings;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(SettingsCase)

class FormatterSettingsAccessorTest : public FormatterParamTest<SettingsCase> {};

TEST_P(FormatterSettingsAccessorTest, ReturnsConstructedSettings)
{
    const Formatter formatter(GetParam().settings);

    EXPECT_EQ(formatter.settings(), GetParam().settings);
}

INSTANTIATE_TEST_SUITE_P(Values, FormatterSettingsAccessorTest, ::testing::Values
(
      SettingsCase{test_case_name("Default"),           Settings{}}
    , SettingsCase{test_case_name("TabsSizeTwo"),       make({.indent_style = IndentStyle::Tabs, .indent_size = 2})}
    , SettingsCase{test_case_name("SpacesSizeEight"),   make({.indent_size = 8})}
    , SettingsCase{test_case_name("KeepIndent"),        make({.indent_style = IndentStyle::Keep})}
    , SettingsCase{test_case_name("KeepSizeTwo"),       make({.indent_style = IndentStyle::Keep, .indent_size = 2})}
    , SettingsCase{test_case_name("NormalizeIndent"),   make({.indent_style = IndentStyle::Normalize})}
    , SettingsCase{test_case_name("CrlfLineEndings"),   make({.line_ending = LineEndingStyle::Crlf})}
    , SettingsCase{test_case_name("NormalizeLineEndings"), make({.line_ending = LineEndingStyle::Normalize})}
),
::testing::PrintToStringParamName());

class FormatterPassInteractionTest : public FormatterTestBase {};

TEST_F(FormatterPassInteractionTest, BraceAndSpacingPassesCompose)
{
    const Settings settings
    (
          IndentStyle::Spaces
        , Settings::DEFAULT_INDENT_SIZE
        , BraceStyle::Allman
        , BraceStyle::Leave
        , LineEndingStyle::Keep
        , true  // AroundOperators
    );

    expect_formatting(settings, R"(void f() {
int x=1+2;
}
)", R"(void f()
{
    int x = 1 + 2;
}
)");
}
