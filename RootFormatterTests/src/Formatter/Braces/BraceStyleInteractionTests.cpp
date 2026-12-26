#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterBraceStyleInteractionTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleInteractionTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected, GetParam().preserves_order);
}

INSTANTIATE_TEST_SUITE_P(BraceStyleInteraction, FormatterBraceStyleInteractionTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("KeepKeepsBraceLayout"),
        Settings{},
        R"(int main()
{
    return 0;
}
)",
        R"(int main()
{
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("BothBraceParametersConvergeToAllman"),
        make_active({.brace_style = BraceStyle::Allman, .single_line_brace_style = BraceStyle::Attach}),
        R"(if (a) { x(); } else { y(); }
)",
        R"(if (a)
{
    x();
}
else
{
    y();
}
)"
    },
    FormatSettingsCase{
        test_case_name("BothBraceParametersConvergeToAttach"),
        make_active({.brace_style = BraceStyle::Attach, .single_line_brace_style = BraceStyle::Allman}),
        R"(if (a) { x(); } else { y(); }
)",
        R"(if (a) {
    x();
} else {
    y();
}
)"
    }
),
::testing::PrintToStringParamName());
