#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterLineEndingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterLineEndingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(LineEndings, FormatterLineEndingTest, ::testing::Values
(
    FormatSettingsCase{
          test_case_name("DefaultKeepsCrlf")
        , make_active()
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("LfConvertsCrlfInput")
        , make_active({.line_ending = LineEndingStyle::Lf})
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfConvertsLfInput")
        , make_active({.line_ending = LineEndingStyle::Crlf})
        , "int main() {\nreturn 0;\n}\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("LfConvertsMixedInput")
        , make_active({.line_ending = LineEndingStyle::Lf})
        , "int a;\r\nint b;\nint c;\r\n"
        , "int a;\nint b;\nint c;\n"
    },
    FormatSettingsCase{
          test_case_name("KeepPreservesMixedLineEndings")
        , make_active()
        , "int a;\r\nint b;\nint c;\r\n"
        , "int a;\r\nint b;\nint c;\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeUsesMostFrequent")
        , make_active({.line_ending = LineEndingStyle::Normalize})
        , "int a;\r\nint b;\r\nint c;\n"
        , "int a;\r\nint b;\r\nint c;\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeUsesMostFrequentLf")
        , make_active({.line_ending = LineEndingStyle::Normalize})
        , "int a;\nint b;\nint c;\r\n"
        , "int a;\nint b;\nint c;\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeTiePrefersLf")
        , make_active({.line_ending = LineEndingStyle::Normalize})
        , "int a;\r\nint b;\n"
        , "int a;\nint b;\n"
    },
    FormatSettingsCase{
          test_case_name("KeepWithAllmanKeepsCrlf")
        , make_active({.brace_style = BraceStyle::Allman})
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main()\r\n{\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepWithAttachKeepsCrlf")
        , make_active({.brace_style = BraceStyle::Attach})
        , "int main()\r\n{\r\nreturn 0;\r\n}\r\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfWithMissingFinalNewline")
        , make_active({.line_ending = LineEndingStyle::Crlf})
        , "int x = 1;"
        , "int x = 1;\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfBlankLinesStayEmpty")
        , make_active({.line_ending = LineEndingStyle::Crlf, .blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , "int a;\n\nint b;\n"
        , "int a;\r\n\r\nint b;\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfConvertsMultilineRawString")
        // Raw string content is not converted: line breaks inside
        // the literal stay as in the source, otherwise the string value changes.
        , make_active({.line_ending = LineEndingStyle::Crlf})
        , "const char* s = R\"(a\n b\n)\";\n"
        , "const char* s = R\"(a\n b\n)\";\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepPreservesRawStringContentInCrlfFile")
        , make_active()
        , "const char* s = R\"(a\n b\n)\";\r\n"
        , "const char* s = R\"(a\n b\n)\";\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeKeepsRawStringContent")
        // Normalize converts code line endings to CRLF, but line breaks
        // inside a raw string remain part of the literal and are not converted.
        , make_active({.line_ending = LineEndingStyle::Normalize})
        , "int a;\r\nint b;\r\nconst char* s = R\"(x\n)\";\r\n"
        , "int a;\r\nint b;\r\nconst char* s = R\"(x\n)\";\r\n"
    }
),
::testing::PrintToStringParamName());
