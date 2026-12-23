#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterContinuationIndentTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterContinuationIndentTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(ContinuationIndent, FormatterContinuationIndentTest, ::testing::Values
(
    FormatCase{
        test_case_name("WrappedCallArgumentsGetContinuationIndent"),
        R"(void f() {
foo(
a,
b);
}
)",
        R"(void f() {
    foo(
        a,
        b);
}
)"
    },
    FormatCase{
        test_case_name("MultilineInitializerListIsIndentedAndClosesAtStatementLevel"),
        R"(void f() {
std::vector<int> v = {
1,
2
};
}
)",
        R"(void f() {
    std::vector<int> v = {
        1,
        2
    };
}
)"
    },
    FormatCase{
        test_case_name("LambdaBodyAndClosingLineAreIndented"),
        R"(void f() {
foo([] {
bar();
});
}
)",
        R"(void f() {
    foo([] {
        bar();
    });
}
)"
    },
    FormatCase{
        test_case_name("TernaryContinuationLinesAreIndented"),
        R"(int x = condition
? value
: other;
)",
        R"(int x = condition
    ? value
    : other;
)"
    },
    FormatCase{
        test_case_name("ConstructorInitializerListIsIndented"),
        R"(C::C()
: a(1)
, b(2)
{
}
)",
        R"(C::C()
    : a(1)
    , b(2)
{
}
)"
    },
    FormatCase{
        test_case_name("WrappedParameterList"),
        R"(void f(
int a,
int b) {
}
)",
        R"(void f(
    int a,
    int b) {
}
)"
    },
    FormatCase{
        test_case_name("ClosingParenLineIsDedented"),
        R"(void f() {
foo(
a
);
}
)",
        R"(void f() {
    foo(
        a
    );
}
)"
    }
),
::testing::PrintToStringParamName());
