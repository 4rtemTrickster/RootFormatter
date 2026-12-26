#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;

// An unset blank line setting leaves its part of the layout alone: a partially
// specified BlankLines section applies only what it says, and no section at
// all applies nothing.
class FormatterBlankLinesPartialTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBlankLinesPartialTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(Partial, FormatterBlankLinesPartialTest, ::testing::Values
(
    FormatSettingsCase{
          test_case_name("OnlyKeepMaxClampsRuns")
        , make({.blank_lines = {.keep_max_in_code = 1}})
        , R"(void f()
{

    g();


    h();
}
void i()
{
}
)"
        , R"(void f()
{

    g();

    h();
}
void i()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("OnlyRemoveFlagRemovesNextToBraces")
        , make({.blank_lines = {.remove_after_open_brace_in_code = true}})
        , R"(void f()
{

    g();


    h();
}
)"
        , R"(void f()
{
    g();


    h();
}
)"
    },
    FormatSettingsCase{
          test_case_name("OnlyCountsInsertAndTrim")
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 2}}})
        , R"(void a()
{
}
void b()
{
    x();



    y();
}



void c()
{
}
)"
        , R"(void a()
{
}


void b()
{
    x();



    y();
}


void c()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("NoBlankLinesSettingsIsNoop")
        , make()
        , R"(void f()
{

    g();



    h();
}
void i()
{
}
)"
        , R"(void f()
{

    g();



    h();
}
void i()
{
}
)"
    },
    FormatSettingsCase{
          // Under Keep the line pass preserves the "\t" line; the blank pass
          // counts it as part of the run and the clamp removes it.
          test_case_name("KeepStyleWithBlankLinesActive")
        , make({.indent_style = IndentStyle::Keep, .blank_lines = TestSettings::active_blank_lines({.keep_max_in_code = 1})})
        , "void f()\n{\n    g();\n\n\t\n\n    h();\n}\n"
        , "void f()\n{\n    g();\n\n    h();\n}\n"
    }
),
::testing::PrintToStringParamName());
