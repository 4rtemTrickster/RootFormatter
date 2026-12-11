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
    , SettingsCase{"TabsWidthTwo",      Settings(IndentStyle::Tabs, 2)}
    , SettingsCase{"SpacesWidthEight",  Settings(IndentStyle::Spaces, 8)}
),
::testing::PrintToStringParamName());
