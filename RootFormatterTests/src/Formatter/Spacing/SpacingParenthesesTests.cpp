#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterParenthesesSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterParenthesesSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(ParenthesesSpacing, FormatterParenthesesSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // inside_parentheses: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ParensInsidePadded"),
        make_active({.inside_parentheses = true}),
        R"(void f() {
g(a, b);
}
)",
        R"(void f() {
    g( a, b );
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideNested"),
        make_active({.inside_parentheses = true}),
        R"(void f() {
g(g(a));
}
)",
        R"(void f() {
    g( g( a ) );
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideSingleSpace"),
        make({.inside_parentheses = true}),
        R"(g(  a  );
)",
        R"(g( a );
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideIfHeader"),
        make_active({.inside_parentheses = true}),
        R"(void f() {
if(x) g();
}
)",
        R"(void f() {
    if( x ) g();
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideWithKeywordParens"),
        make_active({.before_keyword_parens = true, .inside_parentheses = true}),
        R"(void f() {
if(x) g();
}
)",
        R"(void f() {
    if ( x ) g();
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideCast"),
        make({.inside_parentheses = true}),
        R"(int y=(int)x;
)",
        R"(int y=( int )x;
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideKeepsComment"),
        make({.inside_parentheses = true}),
        R"(g(/*c*/a);
)",
        R"(g( /*c*/a );
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideWithComma"),
        make({.after_comma = true, .inside_parentheses = true}),
        R"(g(a,b);
)",
        R"(g( a, b );
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideTrailingComma"),
        make({.after_comma = true, .inside_parentheses = true}),
        R"(g(a,);
)",
        R"(g( a,);
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotPadForSemicolons"),
        make_active({.after_comma = true, .inside_parentheses = true}),
        R"(void f() {
for(;;) g();
}
)",
        R"(void f() {
    for(;;) g();
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotTouchEmpty"),
        make({.inside_parentheses = true}),
        R"(g( );
h();
)",
        R"(g( );
h();
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotTouchMultiLine"),
        make_active({.inside_parentheses = true}),
        R"(g(
a
);
)",
        R"(g(
    a
);
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotTouchString"),
        make({.inside_parentheses = true}),
        R"CPP(g("( a )");
)CPP",
        R"CPP(g( "( a )" );
)CPP"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotTouchPreprocessor"),
        make({.inside_parentheses = true}),
        R"(#define M(a) g(a)
)",
        R"(#define M(a) g(a)
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_parentheses: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ParensInsideCompacted"),
        make_active({.inside_parentheses = false}),
        R"(void f() {
g( a, b );
}
)",
        R"(void f() {
    g(a, b);
}
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideCompactedNested"),
        make({.inside_parentheses = false}),
        R"(g( g( a ) );
)",
        R"(g(g(a));
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_empty_parentheses
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("EmptyParensSpaced"),
        make({.inside_empty_parentheses = true}),
        R"(void f() {}
)",
        R"(void f( ) {}
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyParensCompacted"),
        make({.inside_empty_parentheses = false}),
        R"(void f( ) {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyParensDoesNotTouchNonEmpty"),
        make({.inside_empty_parentheses = true}),
        R"(g(a);
)",
        R"(g(a);
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyParensDoesNotTouchMultiLine"),
        make({.inside_empty_parentheses = true}),
        R"(g(
);
)",
        R"(g(
);
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyParensDoesNotTouchOperatorName"),
        make({.inside_empty_parentheses = true}),
        R"(void operator()();
)",
        R"(void operator()( );
)"
    },
    FormatSettingsCase{
        test_case_name("BothParenSettingsTogether"),
        make({.inside_parentheses = true, .inside_empty_parentheses = true}),
        R"(f(a);
g();
)",
        R"(f( a );
g( );
)"
    },

    FormatSettingsCase{
        test_case_name("ParensInsideCommentOnlyIsNotEmpty"),
        make({.inside_parentheses = true}),
        R"(f(/*c*/);
)",
        R"(f( /*c*/ );
)"
    },
    FormatSettingsCase{
        test_case_name("CommentOnlyParensIgnoreEmptySetting"),
        make({.inside_empty_parentheses = true}),
        R"(f(/*c*/);
)",
        R"(f(/*c*/);
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideDoesNotTouchDirectiveParens"),
        make({.inside_parentheses = true}),
        R"(#if (X)
#endif
)",
        R"(#if (X)
#endif
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyParensDoesNotTouchOperatorCall"),
        make({.inside_empty_parentheses = true}),
        R"(x.operator()( a );
)",
        R"(x.operator()( a );
)"
    },
    FormatSettingsCase{
        test_case_name("ParensInsideCrlfPreserved"),
        make({.inside_parentheses = true}),
        "g(a);\r\n",
        "g( a );\r\n"
    },

    //////////////////////////////////////////////////////////////////////////
    // No keys set: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ParensKeepWhenUnset"),
        make({}),
        R"(g(a);
g();
)",
        R"(g(a);
g();
)"
    }
),
::testing::PrintToStringParamName());
