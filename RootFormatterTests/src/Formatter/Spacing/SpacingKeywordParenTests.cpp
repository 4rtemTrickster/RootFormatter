#include <gtest/gtest.h>

#include "Formatter/Spacing/SpacingTestSupport.h"

using SpacingTest::settings;

class FormatterKeywordParenSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterKeywordParenSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(KeywordParenSpacing, FormatterKeywordParenSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // before_keyword_parens: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("KeywordParensSpaced"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
if(x) g();
while(y) h();
switch(z) {}
}
)",
        R"(void f() {
    if (x) g();
    while (y) h();
    switch (z) {}
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensSpacedFor"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
for(int i=0;i<n;++i) g(i);
}
)",
        R"(void f() {
    for (int i=0;i<n;++i) g(i);
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensSpacedCatch"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
try { g(); } catch(...) {}
}
)",
        R"(void f() {
    try { g(); } catch (...) {}
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensSpacedIfConstexpr"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
if constexpr(x) g();
}
)",
        R"(void f() {
    if constexpr (x) g();
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensSpacedDoWhile"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
do { g(); } while(x);
}
)",
        R"(void f() {
    do { g(); } while (x);
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensForRangeFor"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
for(int x : xs) {}
}
)",
        R"(void f() {
    for (int x : xs) {}
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensDoNotTouchCalls"),
        settings({.before_keyword_parens = true}),
        R"(void f() {
foo (x);
}
)",
        R"(void f() {
    foo (x);
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensDoNotTouchMacroDirectives"),
        settings({.before_keyword_parens = true}),
        R"(#if (X)
#endif
)",
        R"(#if (X)
#endif
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // before_keyword_parens: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("KeywordParensRemovedWhenFalse"),
        settings({.before_keyword_parens = false}),
        R"(void f() {
if (x) g();
}
)",
        R"(void f() {
    if(x) g();
}
)"
    }
),
::testing::PrintToStringParamName());
