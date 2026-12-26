#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>

#include "Settings/Settings.h"
#include "Settings/SettingsTestCases.h"
#include "TestSettings.h"
#include "TestUtils.h"

class SettingsFileTest : public ::testing::TestWithParam<ValidSettingsCase> {};

TEST_P(SettingsFileTest, ReadsAndParsesFile)
{
    const ValidSettingsCase& test_case = GetParam();
    const TestUtils::TempFile file(test_case.yaml, ".yaml");

    TestSettings::expect_eq(Settings::FromFile(file.path()), test_case.expected);
}

INSTANTIATE_TEST_SUITE_P(ValidFiles, SettingsFileTest, ::testing::ValuesIn(valid_settings_cases()),
::testing::PrintToStringParamName());

class SettingsInvalidFileTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidFileTest, ThrowsOnInvalidFile)
{
    const TestUtils::TempFile file(GetParam().yaml, ".yaml");

    EXPECT_THROW((void)Settings::FromFile(file.path()), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(InvalidFiles, SettingsInvalidFileTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());

TEST(SettingsMissingFileTest, ThrowsOnMissingFile)
{
    EXPECT_THROW((void)Settings::FromFile("definitely_missing_settings_12345.yaml"), std::runtime_error);
}

TEST(SettingsExampleConfigTest, ShippedExampleConfigParses)
{
    // The example config must stay valid for the parser: drift between
    // the documentation and the settings schema would otherwise go unnoticed.
    const Settings settings = Settings::FromFile(std::filesystem::path(ROOTFORMATTER_SOURCE_DIR) / "config" / "format.example.yaml");

    TestSettings::expect_eq(settings, TestSettings::make
    ({
          // The example config pins Style: Spaces and Size: 4 explicitly, so
          // assert the literals instead of coupling to Settings defaults.
          .indent_style = IndentStyle::Spaces
        , .indent_size = 4
        , .brace_style = BraceStyle::Attach
        , .around_operators = true
        , .after_comma = true
        , .before_keyword_parens = true
        , .inside_parentheses = true
        , .inside_empty_parentheses = false
        , .inside_braces = true
        , .inside_empty_braces = false
        , .inside_angle_brackets = true
        , .inside_empty_angle_brackets = false
        , .before_angle_brackets = true
        // The example config documents exactly the pre-no-op active blank rules.
        , .blank_lines = TestSettings::active_blank_lines()
    }));
}
