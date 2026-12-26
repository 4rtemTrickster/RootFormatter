#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterBlankLinesMaxTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBlankLinesMaxTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(KeepMax, FormatterBlankLinesMaxTest, ::testing::Values
(
    // The "around" counts are pinned so that only the KeepMax limits decide.
    FormatSettingsCase{
          test_case_name("DeclarationsAreClampedToConfiguredMax")
        , make_active({.blank_lines = {.keep_max_in_declarations = 1, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , R"(int a;



int b;
)"
        , R"(int a;

int b;
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsKeepShorterRuns")
        , make_active({.blank_lines = {.keep_max_in_declarations = 1, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , R"(int a;

int b;
)"
        , R"(int a;

int b;
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsDefaultMaxIsTwo")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 2}}})
        , R"(int a;



int b;
)"
        , R"(int a;


int b;
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsMaxZeroRemovesEveryBlankLine")
        , make_active({.blank_lines = {.keep_max_in_declarations = 0, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , R"(int a;


int b;
)"
        , R"(int a;
int b;
)"
    },
    FormatSettingsCase{
          test_case_name("CodeIsClampedToConfiguredMax")
        , make_active({.blank_lines = {.keep_max_in_code = 1}})
        , R"(void f()
{
    g();



    g();
}
)"
        , R"(void f()
{
    g();

    g();
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeKeepsUpToDefaultMax")
        , make_active()
        , R"(void f()
{
    g();


    g();
}
)"
        , R"(void f()
{
    g();


    g();
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeMaxZeroRemovesEveryBlankLine")
        , make_active({.blank_lines = {.keep_max_in_code = 0}})
        , R"(void f()
{
    g();

    g();
}
)"
        , R"(void f()
{
    g();
    g();
}
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationAndCodeLimitsAreIndependent")
        , make
          ({
              .blank_lines =
                {
                    .keep_max_in_declarations = 1
                  , .keep_max_in_code         = 3
                  , .count_of_blank_lines     = {.around_other_definitions_and_declarations = 4}
                }
          })
        , R"(int a;




void f()
{
    g();




    g();
}
)"
        , R"(int a;

void f()
{
    g();



    g();
}
)"
    },
    FormatSettingsCase{
          test_case_name("ClassBodyUsesDeclarationLimit")
        , make_active({.blank_lines = {.keep_max_in_declarations = 1, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , R"(class A
{
    int x;



    int y;
};
)"
        , R"(class A
{
    int x;

    int y;
};
)"
    },
    FormatSettingsCase{
          test_case_name("NamespaceBodyUsesDeclarationLimit")
        , make_active({.blank_lines = {.keep_max_in_declarations = 1, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , R"(namespace N
{
    int x;



    int y;
}
)"
        , R"(namespace N
{
    int x;

    int y;
}
)"
    },
    FormatSettingsCase{
          test_case_name("InlineMethodBodyUsesCodeLimit")
        , make
          ({
              .blank_lines =
                {
                    .keep_max_in_declarations = 1
                  , .keep_max_in_code         = 3
                  , .count_of_blank_lines     = {.around_other_definitions_and_declarations = 3}
                }
          })
        , R"(class A
{
    int x;


    void f()
    {
        g();



        g();
    }
};
)"
        , R"(class A
{
    int x;

    void f()
    {
        g();



        g();
    }
};
)"
    },
    FormatSettingsCase{
          test_case_name("BlankRunsAtFileStartAndEndAreKept")
        , make_active({.blank_lines = {.keep_max_in_declarations = 0}})
        , R"(


int a;


)"
        , R"(


int a;


)"
    },
    FormatSettingsCase{
          test_case_name("WhitespaceOnlyLinesCountAsBlank")
        , make_active({.blank_lines = {.keep_max_in_declarations = 2, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , "int a;\n   \n\t\n\nint b;\n"
        , R"(int a;


int b;
)"
    },
    FormatSettingsCase{
          test_case_name("CrlfBlankRunsAreClamped")
        , make_active({.blank_lines = {.keep_max_in_declarations = 1, .count_of_blank_lines = {.around_other_definitions_and_declarations = 3}}})
        , "int a;\r\n\r\n\r\n\r\nint b;\r\n"
        , "int a;\r\n\r\nint b;\r\n"
    },
    FormatSettingsCase{
          test_case_name("BlankLinesInsideRawStringAreKept")
        , make_active({.blank_lines = {.keep_max_in_declarations = 0}})
        , R"CPP(const char* s = R"(




)";
)CPP"
        , R"CPP(const char* s = R"(




)";
)CPP"
    },
    FormatSettingsCase{
          test_case_name("BlankLinesInsideBlockCommentAreKept")
        , make_active({.blank_lines = {.keep_max_in_code = 0}})
        , R"(void f()
{
    /* a



    b */
    g();
}
)"
        , R"(void f()
{
    /* a



    b */
    g();
}
)"
    },
    FormatSettingsCase{
          // The empty line is the last line of the macro: removing it would
          // splice the next statement into the directive.
          test_case_name("BlankLineAfterLineContinuationIsKept")
        , make_active({.blank_lines = {.keep_max_in_declarations = 0}})
        , R"(#define X \

int b;
)"
        , R"(#define X \

int b;
)"
    }
),
::testing::PrintToStringParamName());
