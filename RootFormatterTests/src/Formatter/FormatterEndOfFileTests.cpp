#include <gtest/gtest.h>

#include <string>

#include "Formatter/EndOfFile.h"
#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;

namespace
{

// Parameter: final newline style, terminator, input text and expected result.
struct EndOfFileCase
{
    test_case_name name;
    FinalNewlineStyle style;
    std::string terminator;
    std::string input;
    std::string expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(EndOfFileCase)

}  // namespace

class EndOfFileApplyTest : public ::testing::TestWithParam<EndOfFileCase> {};

TEST_P(EndOfFileApplyTest, AppliesStyle)
{
    const EndOfFileCase& test_case = GetParam();

    EXPECT_EQ(test_case.expected, EndOfFile::Apply(test_case.input, test_case.style, test_case.terminator));
    EXPECT_EQ(test_case.expected, EndOfFile::Apply(test_case.expected, test_case.style, test_case.terminator));
}

INSTANTIATE_TEST_SUITE_P(Styles, EndOfFileApplyTest, ::testing::Values
(
      EndOfFileCase{test_case_name("KeepMissingNewline"),           FinalNewlineStyle::Keep,   "\n",   "int x;",       "int x;"     }
    , EndOfFileCase{test_case_name("KeepPresentNewline"),           FinalNewlineStyle::Keep,   "\n",   "int x;\n",     "int x;\n"   }
    , EndOfFileCase{test_case_name("KeepMultipleNewlines"),         FinalNewlineStyle::Keep,   "\n",   "int x;\n\n",   "int x;\n\n" }
    , EndOfFileCase{test_case_name("AddMissingLf"),                 FinalNewlineStyle::Add,    "\n",   "int x;",       "int x;\n"   }
    , EndOfFileCase{test_case_name("AddMissingCrlf"),               FinalNewlineStyle::Add,    "\r\n", "int x;",       "int x;\r\n" }
    , EndOfFileCase{test_case_name("AddKeepsSingleNewline"),        FinalNewlineStyle::Add,    "\n",   "int x;\n",     "int x;\n"   }
    , EndOfFileCase{test_case_name("AddCollapsesMultipleNewlines"), FinalNewlineStyle::Add,    "\n",   "int x;\n\n\n", "int x;\n"   }
    , EndOfFileCase{test_case_name("AddNormalizesMixedTailToCrlf"), FinalNewlineStyle::Add,    "\r\n", "int x;\n\r\n", "int x;\r\n" }
    , EndOfFileCase{test_case_name("AddEmptyStaysEmpty"),           FinalNewlineStyle::Add,    "\n",   "",             ""           }
    , EndOfFileCase{test_case_name("RemovePresentLf"),              FinalNewlineStyle::Remove, "\n",   "int x;\n",     "int x;"     }
    , EndOfFileCase{test_case_name("RemovePresentCrlf"),            FinalNewlineStyle::Remove, "\n",   "int x;\r\n",   "int x;"     }
    , EndOfFileCase{test_case_name("RemoveMultipleNewlines"),       FinalNewlineStyle::Remove, "\n",   "int x;\n\n",   "int x;"     }
    , EndOfFileCase{test_case_name("RemoveMissingNewline"),         FinalNewlineStyle::Remove, "\n",   "int x;",       "int x;"     }
    , EndOfFileCase{test_case_name("RemoveMixedTail"),              FinalNewlineStyle::Remove, "\n",   "int x;\n\r\n", "int x;"     }
    , EndOfFileCase{test_case_name("RemoveLoneCr"),                 FinalNewlineStyle::Remove, "\n",   "int x;\r",     "int x;"     }
    , EndOfFileCase{test_case_name("AddKeepsExistingCrlf"),         FinalNewlineStyle::Add,    "\r\n", "int x;\r\n",   "int x;\r\n" }
    , EndOfFileCase{test_case_name("RemoveEmptyStaysEmpty"),        FinalNewlineStyle::Remove, "\n",   "",             ""           }
),
::testing::PrintToStringParamName());

class FormatterEndOfFileTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterEndOfFileTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(FinalNewline, FormatterEndOfFileTest, ::testing::Values
(
    // Default Keep is a no-op: the source's last line has no terminator and
    // nothing active may add one, so the file end is preserved as is.
    FormatSettingsCase
    {
          test_case_name("DefaultPreservesMissingNewline")
        , Settings{}
        , "int x = 1;"
        , "int x = 1;"
    },
    // An explicitly active style still terminates the last line: only the
    // no-op default changed, not the active formatting behaviour.
    FormatSettingsCase
    {
          test_case_name("SpacesStillTerminatesLastLine")
        , make({.indent_style = IndentStyle::Spaces})
        , "int x = 1;"
        , "int x = 1;\n"
    },
    FormatSettingsCase
    {
          test_case_name("KeepPreservesTrailingBlankLines")
        , Settings{}
        , "int x = 1;\n\n"
        , "int x = 1;\n\n"
    },
    FormatSettingsCase
    {
          test_case_name("AddEnsuresFinalNewline")
        , make({.final_newline = FinalNewlineStyle::Add})
        , "int x = 1;"
        , "int x = 1;\n"
    },
    FormatSettingsCase
    {
          test_case_name("AddCollapsesTrailingBlankLines")
        , make({.final_newline = FinalNewlineStyle::Add})
        , "int x = 1;\n\n\n"
        , "int x = 1;\n"
    },
    FormatSettingsCase
    {
          test_case_name("AddWithCrlfLineEndings")
        , make({.line_ending = LineEndingStyle::Crlf, .final_newline = FinalNewlineStyle::Add})
        , "int x = 1;"
        , "int x = 1;\r\n"
    },
    FormatSettingsCase
    {
          test_case_name("AddWithCrlfKeepsCrlf")
        , make({.line_ending = LineEndingStyle::Crlf, .final_newline = FinalNewlineStyle::Add})
        , "int x = 1;\r\n\r\n"
        , "int x = 1;\r\n"
    },
    FormatSettingsCase
    {
          test_case_name("AddSurvivesIndentNormalize")
        , make({.indent_style = IndentStyle::Normalize, .final_newline = FinalNewlineStyle::Add})
        , "int x = 1;"
        , "int x = 1;\n"
    },
    // Indent detection rebuilds the settings: the final newline style must survive it.
    FormatSettingsCase
    {
          test_case_name("AddSkipsUnterminatedRawString")
        , make({.final_newline = FinalNewlineStyle::Add})
        , "const char* s = R\"(abc"
        , "const char* s = R\"(abc"
    },
    // The final newline may belong to an unterminated token: its content must not change.
    FormatSettingsCase
    {
          test_case_name("AddSkipsUnterminatedRawStringWithNewlines")
        , make({.final_newline = FinalNewlineStyle::Add})
        , "const char* s = R\"(abc\n\n"
        , "const char* s = R\"(abc\n\n"
    },
    FormatSettingsCase
    {
          test_case_name("RemoveSkipsUnterminatedRawStringWithNewline")
        , make({.final_newline = FinalNewlineStyle::Remove})
        , "const char* s = R\"(abc\n"
        , "const char* s = R\"(abc\n"
    },
    FormatSettingsCase
    {
        // A whitespace-only file is not empty: Add still ends it with one break.
          test_case_name("AddOnWhitespaceOnlyFile")
        , make({.line_ending = LineEndingStyle::Crlf, .final_newline = FinalNewlineStyle::Add})
        , "\n"
        , "\r\n"
    },
    FormatSettingsCase
    {
          test_case_name("RemoveStripsFinalNewline")
        , make({.final_newline = FinalNewlineStyle::Remove})
        , "int x = 1;\n"
        , "int x = 1;"
    },
    FormatSettingsCase
    {
          test_case_name("RemoveStripsCrlfWithoutDanglingCr")
        , make({.final_newline = FinalNewlineStyle::Remove})
        , "int x = 1;\r\n"
        , "int x = 1;"
    },
    FormatSettingsCase
    {
          test_case_name("RemoveStripsTrailingBlankLines")
        , make({.final_newline = FinalNewlineStyle::Remove})
        , "int x = 1;\n\n"
        , "int x = 1;"
    },
    FormatSettingsCase
    {
          test_case_name("RemoveMissingNewlineStaysWithout")
        , make({.final_newline = FinalNewlineStyle::Remove})
        , "int x = 1;"
        , "int x = 1;"
    }
),
::testing::PrintToStringParamName());
