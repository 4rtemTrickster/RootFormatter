#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterWhitespaceAndLineEndingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterWhitespaceAndLineEndingTest, FormatsWithSettings)
{
    const auto& param = GetParam();
    expect_formatting(param.settings, param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(WhitespaceAndLineEnding, FormatterWhitespaceAndLineEndingTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("TabIndentationIsNormalizedToSpaces"),
        make_active(),
        "int main() {\n\treturn 0;\n}\n",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("TrailingWhitespaceIsRemoved"),
        make_active(),
        "int main() {   \n    return 0;   \n}   \n",
        R"(int main() {
    return 0;
}
)"},
    FormatSettingsCase{
        // Blank lines inside braces stay empty (not indented) when they are kept.
        test_case_name("BlankLinesStayEmpty"),
        make_active({.blank_lines = {.remove_after_open_brace_in_code = false, .remove_before_close_brace_in_code = false}}),
        R"(int main() {

return 0;

}
)",
        R"(int main() {

    return 0;

}
)"
    },
    FormatSettingsCase{
          // The count is pinned so that the blank line stays and only its
          // CRLF line ending is normalized.
          test_case_name("CrlfBlankLineBecomesEmpty")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , "int a;\r\n\r\nint b;\r\n"
        , "int a;\r\n\r\nint b;\r\n"
    }
),
::testing::PrintToStringParamName());
