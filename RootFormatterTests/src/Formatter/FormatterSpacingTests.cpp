#include <gtest/gtest.h>

#include <optional>

#include "Formatter/FormatterTestSupport.h"

namespace
{

Settings spacing_settings
(
      std::optional<bool> around_operators
    , std::optional<bool> after_comma = std::nullopt
    , std::optional<bool> before_keyword_parens = std::nullopt
)
{
    return Settings
    (
          IndentStyle::Spaces
        , Settings::DEFAULT_INDENT_SIZE
        , BraceStyle::Leave
        , BraceStyle::Leave
        , LineEndingStyle::Keep
        , around_operators
        , after_comma
        , before_keyword_parens
    );
}

}  // namespace

class FormatterSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(Spacing, FormatterSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // around_operators: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        "OperatorsAroundBinary",
        spacing_settings(true),
        R"(int x=1+2*3;
)",
        R"(int x = 1 + 2 * 3;
)"
    },
    FormatSettingsCase{
        "OperatorsAroundComparison",
        spacing_settings(true),
        R"(bool r=a<b&&c>=d;
)",
        R"(bool r = a < b && c >= d;
)"
    },
    FormatSettingsCase{
        "OperatorsAroundAssignment",
        spacing_settings(true),
        R"(void f() {
x+=1;
y<<=2;
}
)",
        R"(void f() {
    x += 1;
    y <<= 2;
}
)"
    },
    FormatSettingsCase{
        "OperatorsAroundTernary",
        spacing_settings(true),
        R"(int y=x?1:2;
)",
        R"(int y = x ? 1 : 2;
)"
    },
    FormatSettingsCase{
        "OperatorsAroundDefaultArgument",
        spacing_settings(true),
        R"(void f(int x=0);
)",
        R"(void f(int x = 0);
)"
    },
    FormatSettingsCase{
        "OperatorsAttachUnary",
        spacing_settings(true),
        R"(int a=-x;
bool b=!x;
int c=*p;
int d=&x;
++i;
i--;
)",
        R"(int a = -x;
bool b = !x;
int c = *p;
int d = &x;
++i;
i--;
)"
    },
    FormatSettingsCase{
        "OperatorsAttachMemberAccess",
        spacing_settings(true),
        R"(int v=A::b;
p -> x = 1;
)",
        R"(int v = A::b;
p->x = 1;
)"
    },
    FormatSettingsCase{
        "OperatorsAlreadyCanonical",
        spacing_settings(true),
        R"(int x = 1 + 2;
)",
        R"(int x = 1 + 2;
)"
    },
    FormatSettingsCase{
        "OperatorsDoNotJoinLines",
        spacing_settings(true),
        R"(int x = a +
b;
)",
        R"(int x = a +
b;
)"
    },
    FormatSettingsCase{
        "OperatorsDoNotTouchOperatorName",
        spacing_settings(true),
        R"(std::ostream& operator<<(std::ostream& os, int x);
)",
        R"(std::ostream& operator<<(std::ostream& os, int x);
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // around_operators: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        "CompactBinary",
        spacing_settings(false),
        R"(int x = 1 + 2 * 3;
)",
        R"(int x=1+2*3;
)"
    },
    FormatSettingsCase{
        "CompactKeepsTokenBoundaries",
        spacing_settings(false),
        R"(int y = a - -b;
)",
        R"(int y=a- -b;
)"
    },
    FormatSettingsCase{
        "CompactKeepsSpacesAroundAngles",
        spacing_settings(false),
        R"(bool r = a < b;
)",
        R"(bool r=a < b;
)"
    },
    FormatSettingsCase{
        "CompactTernary",
        spacing_settings(false),
        R"(int y = x ? 1 : 2;
)",
        R"(int y=x?1:2;
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // after_comma
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        "CommaAfterArguments",
        spacing_settings(std::nullopt, true),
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
        "CommaAfterTemplateArguments",
        spacing_settings(std::nullopt, true),
        R"(std::map<int,int> m;
)",
        R"(std::map<int, int> m;
)"
    },
    FormatSettingsCase{
        "CommaAfterInitializerList",
        spacing_settings(std::nullopt, true),
        R"(int a[]={1,2};
)",
        R"(int a[]={1, 2};
)"
    },
    FormatSettingsCase{
        "CommaKeepsTrailingComma",
        spacing_settings(std::nullopt, true),
        R"(int a[]={1, 2,};
)",
        R"(int a[]={1, 2,};
)"
    },
    FormatSettingsCase{
        "CommaRemovedWhenFalse",
        spacing_settings(std::nullopt, false),
        R"(void f() {
g(a, b);
}
)",
        R"(void f() {
    g(a,b);
}
)"
    },
    FormatSettingsCase{
        "CommaDoesNotTouchMacroParameters",
        spacing_settings(std::nullopt, true),
        R"(#define M(a,b) g(a,b)
)",
        R"(#define M(a,b) g(a,b)
)"
    },
    FormatSettingsCase{
        "CommaDoesNotTouchOperatorName",
        spacing_settings(std::nullopt, true),
        R"(void operator,(int x);
)",
        R"(void operator,(int x);
)"
    },
    FormatSettingsCase{
        "ForSemicolonsSpaced",
        spacing_settings(std::nullopt, true),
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
        "ForSemicolonsCompact",
        spacing_settings(std::nullopt, false),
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
        "ForEmptyHeaderKeepsCompact",
        spacing_settings(std::nullopt, true),
        R"(void f() {
for(;;) g();
}
)",
        R"(void f() {
    for(;;) g();
}
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // before_keyword_parens
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        "KeywordParensSpaced",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensSpacedFor",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensSpacedCatch",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensSpacedIfConstexpr",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensSpacedDoWhile",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensRemovedWhenFalse",
        spacing_settings(std::nullopt, std::nullopt, false),
        R"(void f() {
if (x) g();
}
)",
        R"(void f() {
    if(x) g();
}
)"
    },
    FormatSettingsCase{
        "KeywordParensDoNotTouchCalls",
        spacing_settings(std::nullopt, std::nullopt, true),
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
        "KeywordParensDoNotTouchMacroDirectives",
        spacing_settings(std::nullopt, std::nullopt, true),
        R"(#if (X)
#endif
)",
        R"(#if (X)
#endif
)"
    },

    FormatSettingsCase{
        "SpacingDoesNotTouchStringAndComment",
        spacing_settings(true),
        R"(const char*s="a+b";//x+y
)",
        R"(const char*s = "a+b";//x+y
)"
    },
    FormatSettingsCase{
        "SpacingDoesNotTouchRawString",
        spacing_settings(true),
        R"CPP(const char* r=R"(a  +  b)";
)CPP",
        R"CPP(const char* r = R"(a  +  b)";
)CPP"
    },
    FormatSettingsCase{
        "SpacingDoesNotTouchPreprocessor",
        spacing_settings(true, true, true),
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
        "SpacingDoesNotTouchTemplates",
        spacing_settings(true),
        R"(std::vector<int> v;
foo<bar>(x);
)",
        R"(std::vector<int> v;
foo<bar>(x);
)"
    },
    FormatSettingsCase{
        "SpacingFormatsLambdaBody",
        spacing_settings(true),
        R"(auto f=[=](int x){return x+1;};
)",
        R"(auto f = [=](int x){return x + 1;};
)"
    },
    FormatSettingsCase{
        "SpacingAllFlagsCanonicalInput",
        spacing_settings(true, true, true),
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
        "SpacingCrlfPreserved",
        spacing_settings(true),
        "int x=1+2;\r\n",
        "int x = 1 + 2;\r\n"
    },

    FormatSettingsCase{
        "WordOperatorsKeepSpaces",
        spacing_settings(true),
        R"(void f() {
if (not x) g();
bool c = compl y;
bool d = a and b;
bool e = a or b;
bool h = a xor b;
bool i = a not_eq b;
}
)",
        R"(void f() {
    if (not x) g();
    bool c = compl y;
    bool d = a and b;
    bool e = a or b;
    bool h = a xor b;
    bool i = a not_eq b;
}
)"
    },
    FormatSettingsCase{
        "CompactWordOperatorsKeepSpaces",
        spacing_settings(false),
        R"(bool d = a and b;
bool e = a or b;
)",
        R"(bool d=a and b;
bool e=a or b;
)"
    },
    FormatSettingsCase{
        "CompactKeepsPointerToMember",
        spacing_settings(false),
        R"(auto x = p -> * q;
)",
        R"(auto x=p-> * q;
)"
    },
    FormatSettingsCase{
        "CompactKeepsNumberMemberAccess",
        spacing_settings(false),
        R"(auto y = 1 . foo();
)",
        R"(auto y=1 .foo();
)"
    },
    FormatSettingsCase{
        "ForHeaderLambdaBodyIsNotTouched",
        spacing_settings(std::nullopt, true),
        R"(void f() {
for (auto g = []{ int a; return a; }(); g(); ) {}
}
)",
        R"(void f() {
    for (auto g = []{ int a; return a; }(); g();) {}
}
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // Ключи не заданы: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        "OperatorsKeepWhenUnset",
        spacing_settings(std::nullopt),
        R"(int x=1+2;
)",
        R"(int x=1+2;
)"
    }
),
::testing::PrintToStringParamName());

TEST(FormatterSpacingRobustnessTest, MalformedInputDoesNotThrow)
{
    Formatter formatter(spacing_settings(true, true, true));

    EXPECT_NO_THROW((void)formatter.format(R"(struct { if (x { int a=1+; )"));
}

TEST(FormatterSpacingLargeInputTest, FormatsManyLines)
{
    std::string source;
    for (int i = 0; i < 5000; ++i)
    {
        source += "int x" + std::to_string(i) + "=1+2;\n";
    }

    Formatter formatter(spacing_settings(true));

    const std::string formatted = formatter.format(source);

    EXPECT_NE(formatted.find("int x0 = 1 + 2;"), std::string::npos);
    EXPECT_NE(formatted.find("int x4999 = 1 + 2;"), std::string::npos);
    EXPECT_EQ(formatter.format(formatted), formatted);
}
