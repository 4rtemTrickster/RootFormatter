#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;

namespace
{

// The expected output intentionally reorders characters: the brace and the
// trailing comment swap places (see FormatSettingsCase::preserves_order).
constexpr bool PRESERVES_ORDER = false;

}  // namespace

class FormatterBraceStyleAllmanTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleAllmanTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected, GetParam().preserves_order);
}

INSTANTIATE_TEST_SUITE_P(BraceStyleAllman, FormatterBraceStyleAllmanTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("AllmanFunctionBody"),
        make({.brace_style = BraceStyle::Allman}),
        R"(int main() {
return 0;
}
)",
        R"(int main()
{
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanIfElse"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
if (a) {
x();
} else {
y();
}
}
)",
        R"(void f()
{
    if (a)
    {
        x();
    }
    else
    {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanClassInNamespace"),
        make({.brace_style = BraceStyle::Allman}),
        R"(namespace ns {
class Foo {
public:
int x;
};
}
)",
        R"(namespace ns
{
class Foo
{
public:

int x;
};
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanDoWhile"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
do {
x();
} while (x);
}
)",
        R"(void f()
{
    do
    {
        x();
    }
    while (x);
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanTryCatch"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
try {
x();
} catch (int e) {
y();
}
}
)",
        R"(void f()
{
    try
    {
        x();
    }
    catch (int e)
    {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanDoesNotTouchInitializerList"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
std::vector<int> v = {1, 2};
}
)",
        R"(void f()
{
    std::vector<int> v = {1, 2};
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanDoesNotTouchStringAndCommentBraces"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
const char* s = "if (x) {";
// if (x) {
}
)",
        R"(void f()
{
    const char* s = "if (x) {";
    // if (x) {
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanDoesNotTouchMacroBraces"),
        make({.brace_style = BraceStyle::Allman}),
        R"(#define MACRO(x) { x; }
void f() {
}
)",
        R"(#define MACRO(x) { x; }

void f()
{
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanLambdaBody"),
        make({.brace_style = BraceStyle::Allman}),
        R"(auto f = []() {
return 1;
};
)",
        R"(auto f = []()
{
    return 1;
};
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanExternCBlock"),
        make({.brace_style = BraceStyle::Allman}),
        R"(extern "C" {
int f();
}
)",
        R"(extern "C"
{
    int f();
}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanKeepsBraceAlreadyAtLineStart"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f()
{
int x;
}
)",
        R"(void f()
{
    int x;
}
)"
    },
    FormatSettingsCase{
        // The reverse of the Attach join: the brace moves below the trailing
        // block comment, and the comment stays on the header line.
        test_case_name("AllmanMovesOpenBraceBelowBlockComment"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() { /* c */
}
)",
        R"(void f() /* c */
{
}
)",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        // Same for a block comment spanning several lines.
        test_case_name("AllmanMovesOpenBraceBelowMultilineBlockComment"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() { /* c
   d */
}
)",
        R"(void f() /* c
   d */
{
}
)",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        // The reverse of the Attach join: the brace moves below the trailing
        // line comment, and the comment stays on the header line.
        test_case_name("AllmanMovesOpenBraceBelowLineComment"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() {
if (x) { // c
}
}
)",
        R"(void f()
{
    if (x) // c
    {
    }
}
)",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        test_case_name("AllmanDoesNotMoveBraceBeforeCodeAfterBlockComment"),
        make({.brace_style = BraceStyle::Allman}),
        R"(void f() { /* c */ x();
y();
}
)",
        R"(void f() { /* c */ x();
    y();
}
)"
    }
),
::testing::PrintToStringParamName());
