#include <gtest/gtest.h>

#include "Formatter/FormatterTestSupport.h"

namespace
{

// The expected output intentionally reorders characters: the brace and the
// trailing comment swap places (see FormatSettingsCase::preserves_order).
constexpr bool PRESERVES_ORDER = false;

}  // namespace

class FormatterBraceStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected, GetParam().preserves_order);
}

INSTANTIATE_TEST_SUITE_P(BraceStyle, FormatterBraceStyleTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("AllmanFunctionBody"),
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
        test_case_name("AllmanIfElse"),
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
        test_case_name("AllmanClassInNamespace"),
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
        test_case_name("AllmanDoWhile"),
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
        test_case_name("AllmanTryCatch"),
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
        test_case_name("AttachFromAllman"),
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
        test_case_name("AttachIfElse"),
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
        test_case_name("AttachDoWhile"),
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
        test_case_name("AttachDoesNotJoinPlainWhileLoop"),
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
        test_case_name("LeaveKeepsBraceLayout"),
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
        test_case_name("SingleLineAttachFunction"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanFunction"),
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
        test_case_name("SingleLineAttachIfElse"),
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
        test_case_name("SingleLineAllmanIfElse"),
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
        test_case_name("SingleLineAttachJoinsElseFromNextLine"),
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
        test_case_name("AllmanDoesNotTouchInitializerList"),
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
        test_case_name("AllmanDoesNotTouchStringAndCommentBraces"),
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
        test_case_name("AllmanDoesNotTouchMacroBraces"),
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
        test_case_name("SingleLineAttachDoesNotExpandEmptyBlock"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("AllmanCrlfInput"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main()\r\n{\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("AttachCrlfInput"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "int main()\r\n{\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("AttachDoesNotJoinBraceIntoMacroContinuation"),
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
        test_case_name("AttachDoesNotJoinAfterLineSplice"),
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
        // The brace moves before the comment start, the comment stays.
        test_case_name("AttachJoinsBeforeMultilineBlockComment"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() /* multi
   middle */
{
}
)",
        R"(void f() { /* multi
   middle */
}
)",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        test_case_name("AttachJoinsHeaderEndingWithStringContainingSlashes"),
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
        test_case_name("SingleLineAttachEnum"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(enum E { A, B };
)",
        R"(enum E {
    A, B
};
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachStruct"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(struct S { int x; };
)",
        R"(struct S {
    int x;
};
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachDoWhile"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(do { x(); } while (y);
)",
        R"(do {
    x();
} while (y);
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanDoWhile"),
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
        test_case_name("BothBraceParametersConvergeToAllman"),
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
        test_case_name("BothBraceParametersConvergeToAttach"),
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
        test_case_name("AllmanDoesNotMoveBraceBeforeCodeAfterBlockComment"),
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
        test_case_name("AttachJoinsCatchKeyword"),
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
        test_case_name("AllmanLambdaBody"),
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
        test_case_name("AllmanExternCBlock"),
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
        test_case_name("AllmanKeepsBraceAlreadyAtLineStart"),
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
        // The reverse of the Attach join: the brace moves below the trailing
        // block comment, and the comment stays on the header line.
        test_case_name("AllmanMovesOpenBraceBelowBlockComment"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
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
        test_case_name("SingleLineAllmanDoesNotExpandEmptyBlock"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachJoinsOpenBraceOnOwnLine"),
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
        // The trailing line comment does not block the join: the brace moves
        // before the comment, the comment stays on the header line.
        test_case_name("AttachJoinsOpenBraceBeforeLineComment"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
if (x) // c
{
}
}
)",
        R"(void f() {
    if (x) { // c
    }
}
)",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        // Code after the brace would move onto the comment line: no join.
        test_case_name("AttachDoesNotJoinWhenBraceLineHasCode"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
if (x) // c
{ y();
}
}
)",
        R"(void f() {
    if (x) // c
    { y();
    }
}
)"
    },
    FormatSettingsCase{
        // A line comment spliced with '\' continues to the next line:
        // it is not a trailing comment of the line before the brace.
        test_case_name("AttachDoesNotJoinAfterSplicedLineComment"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() // c \
more
{
}
)",
        R"(void f() // c \
more
{
}
)"
    },
    FormatSettingsCase{
        // A comment on its own line is not a trailing comment.
        test_case_name("AttachDoesNotJoinAfterCommentOnlyLine"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() {
if (x)
// c
{
}
}
)",
        R"(void f() {
    if (x)
    // c
    {
    }
}
)"
    },
    FormatSettingsCase{
        // The brace must not move inside the line comment preceding the block.
        test_case_name("AttachDoesNotJoinBlockCommentAfterLineComment"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f() // x
/* c */
{
}
)",
        R"(void f() // x
/* c */
{
}
)"
    },
    FormatSettingsCase{
        // The brace must not move into the comment found by the walk back.
        test_case_name("AttachDoesNotJoinBlockCommentAfterCommentOnlyLine"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(void f()
// note
/* c */
{
}
)",
        R"(void f()
// note
/* c */
{
}
)"
    },
    FormatSettingsCase{
        // The last "code" character before the line comment is a block
        // comment tail: the brace must not move inside it.
        test_case_name("AttachDoesNotJoinAfterBlockCommentTail"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        R"(int x = 0; /* start
end */ // hmm
{
}
)",
        R"(int x = 0; /* start
end */ // hmm
{
}
)"
    },
    FormatSettingsCase{
        test_case_name("AttachJoinsBeforeLineCommentCrlf"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "void f() {\r\nif (x) // c\r\n{\r\n}\r\n}\r\n",
        "void f() {\r\n    if (x) { // c\r\n    }\r\n}\r\n",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        test_case_name("AttachDoesNotJoinBlockAfterSemicolon"),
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
