#include <gtest/gtest.h>

#include "Formatter/FormatterTestSupport.h"

class FormatterBraceStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(BraceStyle, FormatterBraceStyleTest, ::testing::Values
(
    FormatSettingsCase{
        "AllmanFunctionBody",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanClassInNamespace",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanTryCatch",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AttachFromAllman",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(int main()
{
return 0;
}
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        "AttachIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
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
)",
        R"(void f() {
    if (a) {
        x();
    } else {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        "AttachDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(do
{
x();
}
while (x);
)",
        R"(do {
    x();
} while (x);
)"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinPlainWhileLoop",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(if (x)
{
}
while (y)
{
}
)",
        R"(if (x) {
}
while (y) {
}
)"
    },
    FormatSettingsCase{
        "LeaveKeepsBraceLayout",
        Settings{},
        R"(int main()
{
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
        "SingleLineAttachFunction",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        "SingleLineAllmanFunction",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        R"(int main() { return 0; }
)",
        R"(int main()
{
    return 0;
}
)"
    },
    FormatSettingsCase{
        "SingleLineAttachIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(void f() { if (a) { x(); } else { y(); } }
)",
        R"(void f() {
    if (a) {
        x();
    } else {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        "SingleLineAllmanIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        R"(void f() { if (a) { x(); } else { y(); } }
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
        "SingleLineAttachJoinsElseFromNextLine",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(if (x) { y(); }
else { z(); }
)",
        R"(if (x) {
    y();
} else {
    z();
}
)"
    },
    FormatSettingsCase{
        "AllmanDoesNotTouchInitializerList",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanDoesNotTouchStringAndCommentBraces",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanDoesNotTouchMacroBraces",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "SingleLineAttachDoesNotExpandEmptyBlock",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        "AllmanCrlfInput",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main()\r\n{\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        "AttachCrlfInput",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "int main()\r\n{\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinBraceIntoMacroContinuation",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(#define M(x) \
    foo(x)
{
}
)",
        R"(#define M(x) \
    foo(x)
{
}
)"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinAfterLineSplice",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() \
{
}
)",
        R"(void f() \
{
}
)"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinAfterMultilineBlockComment",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() /* multi
   middle */
{
}
)",
        R"(void f() /* multi
   middle */
{
}
)"
    },
    FormatSettingsCase{
        "AttachJoinsHeaderEndingWithStringContainingSlashes",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f(const char* s = "http://x")
{
}
)",
        R"(void f(const char* s = "http://x") {
}
)"
    },
    FormatSettingsCase{
        "SingleLineAttachEnum",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(enum E { A, B };
)",
        R"(enum E {
    A, B
};
)"
    },
    FormatSettingsCase{
        "SingleLineAttachStruct",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(struct S { int x; };
)",
        R"(struct S {
    int x;
};
)"
    },
    FormatSettingsCase{
        "SingleLineAttachDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(do { x(); } while (y);
)",
        R"(do {
    x();
} while (y);
)"
    },
    FormatSettingsCase{
        "SingleLineAllmanDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        R"(do { x(); } while (y);
)",
        R"(do
{
    x();
}
while (y);
)"
    },
    FormatSettingsCase{
        "BothBraceParametersConvergeToAllman",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Attach),
        R"(if (a) { x(); } else { y(); }
)",
        R"(if (a)
{
    x();
}
else
{
    y();
}
)"
    },
    FormatSettingsCase{
        "BothBraceParametersConvergeToAttach",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Allman),
        R"(if (a) { x(); } else { y(); }
)",
        R"(if (a) {
    x();
} else {
    y();
}
)"
    },
    FormatSettingsCase{
        "AllmanDoesNotMoveBraceBeforeCodeAfterBlockComment",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        R"(void f() { /* c */ x();
y();
}
)",
        R"(void f() { /* c */ x();
    y();
}
)"
    },
    FormatSettingsCase{
        "AttachJoinsCatchKeyword",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
try {
}
catch (...) {
}
}
)",
        R"(void f() {
    try {
    } catch (...) {
    }
}
)"
    },
    FormatSettingsCase{
        "AllmanLambdaBody",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanExternCBlock",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "AllmanKeepsBraceAlreadyAtLineStart",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        "SingleLineAllmanDoesNotExpandEmptyBlock",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        "SingleLineAttachJoinsOpenBraceOnOwnLine",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(if (a)
{ x(); }
)",
        R"(if (a) {
    x();
}
)"
    },
    FormatSettingsCase{
        // Известное ограничение (L2): после строки с // склейка не выполняется.
        "AttachDoesNotJoinAfterLineComment",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
if (x) // c
{
}
}
)",
        R"(void f() {
    if (x) // c
    {
    }
}
)"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinBlockAfterSemicolon",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
int x;
{
}
}
)",
        R"(void f() {
    int x;
    {
    }
}
)"
    }
),
::testing::PrintToStringParamName());
