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
        test_case_name("OperatorsAroundBinary"),
        spacing_settings(true),
        R"(int x=1+2*3;
)",
        R"(int x = 1 + 2 * 3;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundComparison"),
        spacing_settings(true),
        R"(bool r=a<b&&c>=d;
)",
        R"(bool r = a < b && c >= d;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundAssignment"),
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
        test_case_name("OperatorsAroundTernary"),
        spacing_settings(true),
        R"(int y=x?1:2;
)",
        R"(int y = x ? 1 : 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundDefaultArgument"),
        spacing_settings(true),
        R"(void f(int x=0);
)",
        R"(void f(int x = 0);
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAttachUnary"),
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
        test_case_name("OperatorsAttachMemberAccess"),
        spacing_settings(true),
        R"(int v=A::b;
p -> x = 1;
)",
        R"(int v = A::b;
p->x = 1;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAlreadyCanonical"),
        spacing_settings(true),
        R"(int x = 1 + 2;
)",
        R"(int x = 1 + 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotJoinLines"),
        spacing_settings(true),
        R"(int x = a +
b;
)",
        R"(int x = a +
b;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotTouchOperatorName"),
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
        test_case_name("CompactBinary"),
        spacing_settings(false),
        R"(int x = 1 + 2 * 3;
)",
        R"(int x=1+2*3;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsTokenBoundaries"),
        spacing_settings(false),
        R"(int y = a - -b;
)",
        R"(int y=a- -b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsSpacesAroundAngles"),
        spacing_settings(false),
        R"(bool r = a < b;
)",
        R"(bool r=a < b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactTernary"),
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
        test_case_name("CommaAfterArguments"),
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
        test_case_name("CommaAfterTemplateArguments"),
        spacing_settings(std::nullopt, true),
        R"(std::map<int,int> m;
)",
        R"(std::map<int, int> m;
)"
    },
    FormatSettingsCase{
        test_case_name("CommaAfterInitializerList"),
        spacing_settings(std::nullopt, true),
        R"(int a[]={1,2};
)",
        R"(int a[]={1, 2};
)"
    },
    FormatSettingsCase{
        test_case_name("CommaKeepsTrailingComma"),
        spacing_settings(std::nullopt, true),
        R"(int a[]={1, 2,};
)",
        R"(int a[]={1, 2,};
)"
    },
    FormatSettingsCase{
        test_case_name("CommaRemovedWhenFalse"),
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
        test_case_name("CommaDoesNotTouchMacroParameters"),
        spacing_settings(std::nullopt, true),
        R"(#define M(a,b) g(a,b)
)",
        R"(#define M(a,b) g(a,b)
)"
    },
    FormatSettingsCase{
        test_case_name("CommaDoesNotTouchOperatorName"),
        spacing_settings(std::nullopt, true),
        R"(void operator,(int x);
)",
        R"(void operator,(int x);
)"
    },
    FormatSettingsCase{
        test_case_name("ForSemicolonsSpaced"),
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
        test_case_name("ForSemicolonsCompact"),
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
        test_case_name("ForEmptyHeaderKeepsCompact"),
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
        test_case_name("KeywordParensSpaced"),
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
        test_case_name("KeywordParensSpacedFor"),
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
        test_case_name("KeywordParensSpacedCatch"),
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
        test_case_name("KeywordParensSpacedIfConstexpr"),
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
        test_case_name("KeywordParensSpacedDoWhile"),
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
        test_case_name("KeywordParensRemovedWhenFalse"),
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
        test_case_name("KeywordParensDoNotTouchCalls"),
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
        test_case_name("KeywordParensDoNotTouchMacroDirectives"),
        spacing_settings(std::nullopt, std::nullopt, true),
        R"(#if (X)
#endif
)",
        R"(#if (X)
#endif
)"
    },

    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchStringAndComment"),
        spacing_settings(true),
        R"(const char*s="a+b";//x+y
)",
        R"(const char*s = "a+b";//x+y
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchRawString"),
        spacing_settings(true),
        R"CPP(const char* r=R"(a  +  b)";
)CPP",
        R"CPP(const char* r = R"(a  +  b)";
)CPP"
    },
    FormatSettingsCase{
        test_case_name("SpacingDoesNotTouchPreprocessor"),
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
        test_case_name("SpacingDoesNotTouchTemplates"),
        spacing_settings(true),
        R"(std::vector<int> v;
foo<bar>(x);
)",
        R"(std::vector<int> v;
foo<bar>(x);
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingFormatsLambdaBody"),
        spacing_settings(true),
        R"(auto f=[=](int x){return x+1;};
)",
        R"(auto f = [=](int x){return x + 1;};
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingAllFlagsCanonicalInput"),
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
        test_case_name("SpacingCrlfPreserved"),
        spacing_settings(true),
        "int x=1+2;\r\n",
        "int x = 1 + 2;\r\n"
    },

    FormatSettingsCase{
        test_case_name("WordOperatorsKeepSpaces"),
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
        test_case_name("CompactWordOperatorsKeepSpaces"),
        spacing_settings(false),
        R"(bool d = a and b;
bool e = a or b;
)",
        R"(bool d=a and b;
bool e=a or b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsPointerToMember"),
        spacing_settings(false),
        R"(auto x = p -> * q;
)",
        R"(auto x=p-> * q;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsNumberMemberAccess"),
        spacing_settings(false),
        R"(auto y = 1 . foo();
)",
        R"(auto y=1 .foo();
)"
    },
    FormatSettingsCase{
        test_case_name("ForHeaderLambdaBodyIsNotTouched"),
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

    FormatSettingsCase{
        test_case_name("CompactKeepsIncrementBoundary"),
        spacing_settings(false),
        R"(int x = a + +b;
)",
        R"(int x=a+ +b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsDivideDerefBoundary"),
        spacing_settings(false),
        R"(int x = a / *b;
)",
        R"(int x=a/ *b;
)"
    },
    FormatSettingsCase{
        test_case_name("CommentInGapIsNotEdited"),
        spacing_settings(true),
        R"(int x = 1 /*c*/ + 2;
)",
        R"(int x = 1 /*c*/ + 2;
)"
    },
    FormatSettingsCase{
        test_case_name("KeywordParensForRangeFor"),
        spacing_settings(std::nullopt, std::nullopt, true),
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
        test_case_name("OperatorsAroundEnumerator"),
        spacing_settings(true),
        R"(enum E { A=1 };
)",
        R"(enum E { A = 1 };
)"
    },
    FormatSettingsCase{
        test_case_name("PreprocIfBodyIsFormatted"),
        spacing_settings(true),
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
        spacing_settings(true),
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
    // Ключи не заданы: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("OperatorsKeepWhenUnset"),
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
