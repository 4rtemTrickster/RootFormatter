#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterBraceSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(BraceSpacing, FormatterBraceSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // inside_braces: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("BracesInsidePadded"),
        make({.inside_braces = true}),
        R"(void f() {g();}
)",
        R"(void f() { g(); }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideSingleSpace"),
        make({.inside_braces = true}),
        R"(void f() {  g();  }
)",
        R"(void f() { g(); }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideInitializerList"),
        make({.inside_braces = true}),
        R"(int a[]={1,2};
)",
        R"(int a[]={ 1,2 };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideNested"),
        make({.after_comma = true, .inside_braces = true}),
        R"(int a[2][2]={{1},{2}};
)",
        R"(int a[2][2]={ { 1 }, { 2 } };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideEnum"),
        make({.inside_braces = true}),
        R"(enum E {A};
)",
        R"(enum E { A };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideStruct"),
        make({.inside_braces = true}),
        R"(struct S {int x;};
)",
        R"(struct S { int x; };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideNamespace"),
        make({.inside_braces = true}),
        R"(namespace N {int x;}
)",
        R"(namespace N { int x; }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideLambda"),
        make({.inside_braces = true}),
        R"(auto f=[](){return 1;};
)",
        R"(auto f=[](){ return 1; };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideBlockStatement"),
        make({.inside_braces = true}),
        R"(if (x) {y();}
)",
        R"(if (x) { y(); }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideKeepsComment"),
        make({.inside_braces = true}),
        R"(void f() {/*c*/a;}
)",
        R"(void f() { /*c*/a; }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideDoesNotTouchEmpty"),
        make({.inside_braces = true}),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideDoesNotTouchMultiLine"),
        make_active({.inside_braces = true}),
        R"(void f() {
g();
}
)",
        R"(void f() {
    g();
}
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideDoesNotTouchString"),
        make({.inside_braces = true}),
        R"(const char* s="{ a }";
)",
        R"(const char* s="{ a }";
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideDoesNotTouchPreprocessor"),
        make({.inside_braces = true}),
        R"(#define M {x}
)",
        R"(#define M {x}
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideWithComma"),
        make({.after_comma = true, .inside_braces = true}),
        R"(int a[]={1,2};
)",
        R"(int a[]={ 1, 2 };
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideTrailingComma"),
        make({.after_comma = true, .inside_braces = true}),
        R"(int a[]={1,2,};
)",
        R"(int a[]={ 1, 2,};
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideWithOperators"),
        make({.around_operators = true, .inside_braces = true}),
        R"(void f() {int x=1+2;}
)",
        R"(void f() { int x = 1 + 2; }
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideWithParens"),
        make({.inside_parentheses = true, .inside_braces = true}),
        R"(f({a});
)",
        R"(f( { a } );
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideCrlfPreserved"),
        make({.inside_braces = true}),
        "void f() {g();}\r\n",
        "void f() { g(); }\r\n"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_braces: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("BracesInsideCompacted"),
        make({.inside_braces = false}),
        R"(void f() { g(); }
)",
        R"(void f() {g();}
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideCompactedNested"),
        make({.after_comma = true, .inside_braces = false}),
        R"(int a[2][2]={ { 1 }, { 2 } };
)",
        R"(int a[2][2]={{1}, {2}};
)"
    },
    FormatSettingsCase{
        test_case_name("BracesInsideCompactedDoesNotTouchMultiLine"),
        make_active({.inside_braces = false}),
        R"(void f() {
g();
}
)",
        R"(void f() {
    g();
}
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_empty_braces
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("EmptyBracesSpaced"),
        make({.inside_empty_braces = true}),
        R"(void f() {}
)",
        R"(void f() { }
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyBracesCompacted"),
        make({.inside_empty_braces = false}),
        R"(void f() { }
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyBracesCompactedCrlfPreserved"),
        make({.inside_empty_braces = false}),
        "void f() { }\r\n",
        "void f() {}\r\n"
    },
    FormatSettingsCase{
        test_case_name("EmptyBracesDoesNotTouchNonEmpty"),
        make({.inside_empty_braces = true}),
        R"(void f() {g();}
)",
        R"(void f() {g();}
)"
    },
    FormatSettingsCase{
        test_case_name("CommentOnlyBracesIsNotEmpty"),
        make({.inside_braces = true}),
        R"(void f() {/*c*/}
)",
        R"(void f() { /*c*/ }
)"
    },
    FormatSettingsCase{
        test_case_name("CommentOnlyBracesIgnoreEmptySetting"),
        make({.inside_empty_braces = true}),
        R"(void f() {/*c*/}
)",
        R"(void f() {/*c*/}
)"
    },
    FormatSettingsCase{
        test_case_name("BothBraceSettingsTogether"),
        make({.inside_braces = true, .inside_empty_braces = true}),
        R"(void f() {}
void g() {h();}
)",
        R"(void f() { }
void g() { h(); }
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // No keys set: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("BracesKeepWhenUnset"),
        make({}),
        R"(void f() {g();}
void h() {}
)",
        R"(void f() {g();}
void h() {}
)"
    }
),
::testing::PrintToStringParamName());
