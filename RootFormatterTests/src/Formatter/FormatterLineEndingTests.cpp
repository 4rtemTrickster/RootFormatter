#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"

class FormatterLineEndingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterLineEndingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(LineEndings, FormatterLineEndingTest, ::testing::Values
(
    FormatSettingsCase{
          test_case_name("DefaultKeepsCrlf")
        , Settings{}
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("DefaultKeepsLf")
        , Settings{}
        , R"(int main() {
return 0;
}
)"
        , R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
          test_case_name("LfConvertsCrlfInput")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Lf)
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfConvertsLfInput")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)
        , "int main() {\nreturn 0;\n}\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("LfConvertsMixedInput")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Lf)
        , "int a;\r\nint b;\nint c;\r\n"
        , "int a;\nint b;\nint c;\n"
    },
    FormatSettingsCase{
          test_case_name("KeepPreservesMixedLineEndings")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep)
        , "int a;\r\nint b;\nint c;\r\n"
        , "int a;\r\nint b;\nint c;\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeUsesMostFrequent")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)
        , "int a;\r\nint b;\r\nint c;\n"
        , "int a;\r\nint b;\r\nint c;\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeUsesMostFrequentLf")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)
        , "int a;\nint b;\nint c;\r\n"
        , "int a;\nint b;\nint c;\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeTiePrefersLf")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)
        , "int a;\r\nint b;\n"
        , "int a;\nint b;\n"
    },
    FormatSettingsCase{
          test_case_name("KeepWithAllmanKeepsCrlf")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep)
        , "int main() {\r\nreturn 0;\r\n}\r\n"
        , "int main()\r\n{\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepWithAttachKeepsCrlf")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Leave, LineEndingStyle::Keep)
        , "int main()\r\n{\r\nreturn 0;\r\n}\r\n"
        , "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfWithMissingFinalNewline")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)
        , "int x = 1;"
        , "int x = 1;\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfBlankLinesStayEmpty")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)
        , "int a;\n\nint b;\n"
        , "int a;\r\n\r\nint b;\r\n"
    },
    FormatSettingsCase{
          test_case_name("CrlfConvertsMultilineRawString")
        // Raw string content is not converted: line breaks inside
        // the literal stay as in the source, otherwise the string value changes.
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Crlf)
        , "const char* s = R\"(a\n b\n)\";\n"
        , "const char* s = R\"(a\n b\n)\";\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepPreservesRawStringContentInCrlfFile")
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep)
        , "const char* s = R\"(a\n b\n)\";\r\n"
        , "const char* s = R\"(a\n b\n)\";\r\n"
    },
    FormatSettingsCase{
          test_case_name("NormalizeKeepsRawStringContent")
        // Normalize converts code line endings to CRLF, but line breaks
        // inside a raw string remain part of the literal and are not converted.
        , Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Normalize)
        , "int a;\r\nint b;\r\nconst char* s = R\"(x\n)\";\r\n"
        , "int a;\r\nint b;\r\nconst char* s = R\"(x\n)\";\r\n"
    }
),
::testing::PrintToStringParamName());
