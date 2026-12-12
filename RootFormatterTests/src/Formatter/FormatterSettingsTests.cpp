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
      SettingsCase{"Default",           Settings{}}
    , SettingsCase{"TabsSizeTwo",       Settings(IndentStyle::Tabs, 2)}
    , SettingsCase{"SpacesSizeEight",   Settings(IndentStyle::Spaces, 8)}
    , SettingsCase{"KeepIndent",        Settings(IndentStyle::Keep, 4)}
    , SettingsCase{"KeepSizeTwo",       Settings(IndentStyle::Keep, 2)}
    , SettingsCase{"NormalizeIndent",   Settings(IndentStyle::Normalize, 4)}
    , SettingsCase{"CrlfLineEndings",   Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)}
    , SettingsCase{"NormalizeLineEndings", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)}
),
::testing::PrintToStringParamName());
