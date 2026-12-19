#include <gtest/gtest.h>

#include "Formatter/Spacing/SpacingTestSupport.h"

using SpacingTest::settings;

class FormatterCommaSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterCommaSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(CommaSpacing, FormatterCommaSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // after_comma: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("CommaAfterArguments"),
        settings({.after_comma = true}),
        R"(void f() {
g(a,b);
h(a , b);
}
)",
        R"(void f() {
    g(a, b);
    h(a, b);
}
)"
    },
    FormatSettingsCase{
        test_case_name("CommaAfterTemplateArguments"),
        settings({.after_comma = true}),
        R"(std::map<int,int> m;
)",
        R"(std::map<int, int> m;
)"
    },
    FormatSettingsCase{
        test_case_name("CommaAfterInitializerList"),
        settings({.after_comma = true}),
        R"(int a[]={1,2};
)",
        R"(int a[]={1, 2};
)"
    },
    FormatSettingsCase{
        test_case_name("CommaKeepsTrailingComma"),
        settings({.after_comma = true}),
        R"(int a[]={1, 2,};
)",
        R"(int a[]={1, 2,};
)"
    },
    FormatSettingsCase{
        test_case_name("CommaDoesNotTouchMacroParameters"),
        settings({.after_comma = true}),
        R"(#define M(a,b) g(a,b)
)",
        R"(#define M(a,b) g(a,b)
)"
    },
    FormatSettingsCase{
        test_case_name("CommaDoesNotTouchOperatorName"),
        settings({.after_comma = true}),
        R"(void operator,(int x);
)",
        R"(void operator,(int x);
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // after_comma: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("CommaRemovedWhenFalse"),
        settings({.after_comma = false}),
        R"(void f() {
g(a, b);
}
)",
        R"(void f() {
    g(a,b);
}
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // for header semicolons (driven by after_comma)
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ForSemicolonsSpaced"),
        settings({.after_comma = true}),
        R"(void f() {
for(int i=0;i<n;++i) g(i);
}
)",
        R"(void f() {
    for(int i=0; i<n; ++i) g(i);
}
)"
    },
    FormatSettingsCase{
        test_case_name("ForSemicolonsCompact"),
        settings({.after_comma = false}),
        R"(void f() {
for(int i = 0; i < n; ++i) g(i);
}
)",
        R"(void f() {
    for(int i = 0;i < n;++i) g(i);
}
)"
    },
    FormatSettingsCase{
        test_case_name("ForEmptyHeaderKeepsCompact"),
        settings({.after_comma = true}),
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
        test_case_name("ForHeaderLambdaBodyIsNotTouched"),
        settings({.after_comma = true}),
        R"(void f() {
for (auto g = []{ int a; return a; }(); g(); ) {}
}
)",
        R"(void f() {
    for (auto g = []{ int a; return a; }(); g();) {}
}
)"
    }
),
::testing::PrintToStringParamName());
