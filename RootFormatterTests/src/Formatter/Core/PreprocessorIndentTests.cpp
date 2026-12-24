#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterPreprocessorIndentTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterPreprocessorIndentTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(PreprocessorIndent, FormatterPreprocessorIndentTest, ::testing::Values
(
    FormatCase{
        test_case_name("PreprocessorDirectivesStayAtColumnZero"),
        R"(int main() {
  #ifdef _WIN32
return 0;
  #endif
}
)",
        R"(int main() {
#ifdef _WIN32
    return 0;
#endif
}
)"
    },
    FormatCase{
        test_case_name("MacroContinuationLinesArePreserved"),
        R"(#define A(x) \
    x + 1
int main() {
return 0;
}
)",
        R"(#define A(x) \
    x + 1

int main() {
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("MacroContinuationStartingWithHashKeepsIndent"),
        "#define M(x) \\\n    #x\n",
        "#define M(x) \\\n    #x\n"
    },
    FormatCase{
        test_case_name("BalancedIfDefBranchesAreIndented"),
        R"(void f() {
#if A
if (x) {
}
#else
if (y) {
}
#endif
}
)",
        R"(void f() {
#if A
    if (x) {
    }
#else
    if (y) {
    }
#endif
}
)"
    },
    FormatCase{
        // Known limitation: with unbalanced braces in #if/#else
        // branches tree-sitter recovers heuristically, and the first branch
        // stays unindented. The behavior is pinned so changes stay visible.
        test_case_name("UnbalancedIfDefBranchesArePinned"),
        R"(void f() {
#if A
if (x) {
#else
if (y) {
#endif
z();
}
}
)",
        R"(void f() {
#if A
if (x) {
#else
    if (y) {
#endif
        z();
    }
}
)"
    }
),
::testing::PrintToStringParamName());
