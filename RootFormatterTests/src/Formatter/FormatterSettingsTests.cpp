#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"
#include "TestPrint.h"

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
    , SettingsCase{test_case_name("TabsSizeTwo"),       Settings(IndentStyle::Tabs, 2)}
    , SettingsCase{test_case_name("SpacesSizeEight"),   Settings(IndentStyle::Spaces, 8)}
    , SettingsCase{test_case_name("KeepIndent"),        Settings(IndentStyle::Keep, 4)}
    , SettingsCase{test_case_name("KeepSizeTwo"),       Settings(IndentStyle::Keep, 2)}
    , SettingsCase{test_case_name("NormalizeIndent"),   Settings(IndentStyle::Normalize, 4)}
    , SettingsCase{test_case_name("CrlfLineEndings"),   Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)}
    , SettingsCase{test_case_name("NormalizeLineEndings"), Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)}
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
