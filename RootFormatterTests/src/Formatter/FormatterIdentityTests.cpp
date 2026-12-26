#include <gtest/gtest.h>

#include <string>

#include "Formatter/Formatter.h"
#include "Settings/Settings.h"
#include "TestPrint.h"

// The no-op default: with no settings given, formatting must be a byte-level
// identity - every mechanism stays away from the part it would own.
struct IdentityCase
{
    test_case_name name;
    std::string input;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(IdentityCase)

class FormatterIdentityTest : public ::testing::TestWithParam<IdentityCase> {};

TEST_P(FormatterIdentityTest, DefaultSettingsDoNotChangeTheText)
{
    const std::string& input = GetParam().input;

    // expect_formatting cannot be used here: its strip_whitespace invariant
    // would hide byte-level regressions.
    EXPECT_EQ(input, Formatter{}.format(input));
    EXPECT_EQ(input, Formatter{Settings::FromString("")}.format(input));
}

INSTANTIATE_TEST_SUITE_P(Identity, FormatterIdentityTest, ::testing::Values
(
    IdentityCase{ test_case_name("Empty"), "" },
    IdentityCase{ test_case_name("NewlinesOnly"), "\n\n\n" },
    IdentityCase{ test_case_name("WhitespaceOnlyWithoutNewline"), "   \t " },
    IdentityCase{ test_case_name("WhitespaceOnlyLines"), "int a;\n   \n\t\nint b;\n" },
    IdentityCase{ test_case_name("MixedIndentation"), "int main() {\n\t if (x) {\n\t\treturn 0;\n\t }\n}\n" },
    IdentityCase{ test_case_name("TrailingWhitespace"), "int main() {\n\treturn 0;   \n}\n" },
    IdentityCase{ test_case_name("LongBlankRuns"), "int a;\n\n\n\n\n\nint b;\n" },
    IdentityCase{ test_case_name("BlanksNextToBraces"), "void f()\n{\n\n\tg();\n\n}\n" },
    IdentityCase{ test_case_name("AdjacentFunctions"), "void f()\n{\n}\nvoid g()\n{\n}\n" },
    IdentityCase{ test_case_name("CommentsWithBlankRuns"), "// a\n\n\n\n// b\n" },
    IdentityCase{ test_case_name("OddTokenSpacing"), "int  x   =    1 +2;" },
    IdentityCase{ test_case_name("MixedLineEndings"), "int a;\r\nint b;\nint c;\r\n" },
    IdentityCase{ test_case_name("NoFinalNewline"), "int x = 1;" },
    IdentityCase{ test_case_name("LoneTrailingCr"), "int x = 1;\r" },
    IdentityCase{ test_case_name("MultipleTrailingNewlines"), "int x = 1;\n\n\n\n" },
    IdentityCase{ test_case_name("UnterminatedRawString"), "const char* s = R\"(abc\n" }
),
::testing::PrintToStringParamName());
