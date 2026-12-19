#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterControlFlowIndentTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterControlFlowIndentTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(ControlFlowIndent, FormatterControlFlowIndentTest, ::testing::Values
(
    FormatCase{
        test_case_name("SwitchCaseLabelsAndBodiesAreIndented"),
        R"(void f() {
switch (x) {
case 1:
foo();
break;
default:
bar();
}
}
)",
        R"(void f() {
    switch (x) {
        case 1:
            foo();
            break;
        default:
            bar();
    }
}
)"
    },
    FormatCase{
        test_case_name("UnbracedIfElseBodiesAreIndented"),
        R"(void f() {
if (x)
foo();
else
bar();
}
)",
        R"(void f() {
    if (x)
        foo();
    else
        bar();
}
)"
    },
    FormatCase{
        test_case_name("UnbracedRangeBasedForBodyIsIndented"),
        R"(void f() {
for (auto& v : vs)
qux(v);
}
)",
        R"(void f() {
    for (auto& v : vs)
        qux(v);
}
)"
    },
    FormatCase{
        test_case_name("ElseIfChainKeepsSingleIndentLevel"),
        R"(void f() {
if (a) {
x();
} else if (b) {
y();
} else {
z();
}
}
)",
        R"(void f() {
    if (a) {
        x();
    } else if (b) {
        y();
    } else {
        z();
    }
}
)"
    },
    FormatCase{
        test_case_name("CaseBlockBodyAndClosingBraceLevels"),
        R"(void f() {
switch (x) {
case 1: {
y();
break;
}
}
}
)",
        R"(void f() {
    switch (x) {
        case 1: {
            y();
            break;
        }
    }
}
)"
    }
),
::testing::PrintToStringParamName());
