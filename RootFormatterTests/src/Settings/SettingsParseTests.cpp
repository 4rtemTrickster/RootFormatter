#include <gtest/gtest.h>

#include <stdexcept>

#include "Settings/Settings.h"
#include "Settings/SettingsTestCases.h"
#include "TestSettings.h"

class SettingsParseTest : public ::testing::TestWithParam<ValidSettingsCase> {};

TEST_P(SettingsParseTest, ParsesDocument)
{
    const ValidSettingsCase& test_case = GetParam();

    TestSettings::expect_eq(Settings::FromString(test_case.yaml), test_case.expected);
}

INSTANTIATE_TEST_SUITE_P(ValidDocuments, SettingsParseTest, ::testing::ValuesIn(valid_settings_cases()),
::testing::PrintToStringParamName());

class SettingsInvalidTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidTest, ThrowsOnInvalidDocument)
{
    EXPECT_THROW((void)Settings::FromString(GetParam().yaml), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(InvalidDocuments, SettingsInvalidTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());
