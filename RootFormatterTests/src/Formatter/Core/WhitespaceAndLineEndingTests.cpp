#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterWhitespaceAndLineEndingTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterWhitespaceAndLineEndingTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(WhitespaceAndLineEnding, FormatterWhitespaceAndLineEndingTest, ::testing::Values
(
    FormatCase{
        test_case_name("TabIndentationIsNormalizedToSpaces"),
        "int main() {\n\treturn 0;\n}\n",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("TrailingWhitespaceIsRemoved"),
        "int main() {   \n    return 0;   \n}   \n",
        R"(int main() {
    return 0;
}
)"},
    FormatCase{
        test_case_name("BlankLinesStayEmpty"),
        R"(int main() {

return 0;

}
)",
        R"(int main() {

    return 0;

}
)"
    },
    FormatCase{
          test_case_name("CrlfBlankLineBecomesEmpty")
        , "int a;\r\n\r\nint b;\r\n"
        , "int a;\r\n\r\nint b;\r\n"
    }
),
::testing::PrintToStringParamName());
