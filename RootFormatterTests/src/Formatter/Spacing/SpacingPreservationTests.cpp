#include <gtest/gtest.h>

#include "Formatter/Spacing/SpacingTestSupport.h"

using SpacingTest::settings;

class FormatterSpacingPreservationTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterSpacingPreservationTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(SpacingPreservation, FormatterSpacingPreservationTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchStringAndComment"),
        settings({.around_operators = true}),
        R"(const char*s="a+b";//x+y
)",
        R"(const char*s = "a+b";//x+y
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchRawString"),
        settings({.around_operators = true}),
        R"CPP(const char* r=R"(a  +  b)";
)CPP",
        R"CPP(const char* r = R"(a  +  b)";
)CPP"
    },
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchPreprocessor"),
        settings({.around_operators = true, .after_comma = true, .before_keyword_parens = true}),
        R"(#include <map>
#define M(x,y) g(x,y)
#if (X)
#endif
)",
        R"(#include <map>
#define M(x,y) g(x,y)
#if (X)
#endif
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchTemplates"),
        settings({.around_operators = true}),
        R"(std::vector<int> v;
foo<bar>(x);
)",
        R"(std::vector<int> v;
foo<bar>(x);
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingAllFlagsCanonicalInput"),
        settings({.around_operators = true, .after_comma = true, .before_keyword_parens = true}),
        R"(void f() {
if (x) g(a, b + c);
}
)",
        R"(void f() {
    if (x) g(a, b + c);
}
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingCrlfPreserved"),
        settings({.around_operators = true}),
        "int x=1+2;\r\n",
        "int x = 1 + 2;\r\n"
    },
    FormatSettingsCase{
        test_case_name("CommentInGapIsNotEdited"),
        settings({.around_operators = true}),
        R"(int x = 1 /*c*/ + 2;
)",
        R"(int x = 1 /*c*/ + 2;
)"
    },
    FormatSettingsCase{
        test_case_name("PreprocIfBodyIsFormatted"),
        settings({.around_operators = true}),
        R"(#if defined(X)
int y=a+b;
#else
int z=c+d;
#endif
int w=e+f;
)",
        R"(#if defined(X)
int y = a + b;
#else
int z = c + d;
#endif
int w = e + f;
)"
    },
    FormatSettingsCase{
        test_case_name("PreprocIfDirectiveConditionIsNotFormatted"),
        settings({.around_operators = true}),
        R"(#if defined(X)&&defined(Y)
int w=e+f;
#endif
)",
        R"(#if defined(X)&&defined(Y)
int w = e + f;
#endif
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // No keys set: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("OperatorsKeepWhenUnset"),
        settings({}),
        R"(int x=1+2;
)",
        R"(int x=1+2;
)"
    }
),
::testing::PrintToStringParamName());
