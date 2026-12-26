#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

namespace
{

// The expected output intentionally reorders characters: the brace and the
// trailing comment swap places (see FormatSettingsCase::preserves_order).
constexpr bool PRESERVES_ORDER = false;

}  // namespace

class FormatterBraceStyleAttachTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleAttachTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected, GetParam().preserves_order);
}

INSTANTIATE_TEST_SUITE_P(BraceStyleAttach, FormatterBraceStyleAttachTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("AttachFromAllman"),
        make_active({.brace_style = BraceStyle::Attach}),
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
        test_case_name("AttachAcrossBlankLine"),
        make_active({.brace_style = BraceStyle::Attach}),
        R"(void f()

{
int x;
}
)",
        R"(void f() {
    int x;
}
)"
    },
    FormatSettingsCase{
        test_case_name("AttachIfElse"),
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        test_case_name("AttachDoesNotJoinBraceIntoMacroContinuation"),
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
        R"(void f(const char* s = "http://x")
{
}
)",
        R"(void f(const char* s = "http://x") {
}
)"
    },
    FormatSettingsCase{
        test_case_name("AttachJoinsCatchKeyword"),
        make_active({.brace_style = BraceStyle::Attach}),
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
        // The trailing line comment does not block the join: the brace moves
        // before the comment, the comment stays on the header line.
        test_case_name("AttachJoinsOpenBraceBeforeLineComment"),
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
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
        make_active({.brace_style = BraceStyle::Attach}),
        "void f() {\r\nif (x) // c\r\n{\r\n}\r\n}\r\n",
        "void f() {\r\n    if (x) { // c\r\n    }\r\n}\r\n",
        // The brace and the comment swap places by design.
        PRESERVES_ORDER
    },
    FormatSettingsCase{
        test_case_name("AttachDoesNotJoinBlockAfterSemicolon"),
        make_active({.brace_style = BraceStyle::Attach}),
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
