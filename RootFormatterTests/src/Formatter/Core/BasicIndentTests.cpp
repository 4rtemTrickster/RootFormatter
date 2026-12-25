#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterBasicIndentTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterBasicIndentTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(BasicIndent, FormatterBasicIndentTest, ::testing::Values
(
    FormatCase{test_case_name("EmptyInput"), "", ""},
    // Whitespace-only is not empty: the line pass keeps the line count and trims the spaces.
    FormatCase{test_case_name("WhitespaceOnlyBecomesEmptyLines"), "   \n\t\n  ", "\n\n\n"},
    FormatCase{
        test_case_name("AlreadyFormatted"),
        R"(#include <iostream>

int main() {
    std::cout << "Hello, World!" << std::endl;
    return 0;
}
)",
        R"(#include <iostream>

int main() {
    std::cout << "Hello, World!" << std::endl;
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("UnderIndentedFunctionBody"),
        R"(int main() {
return 0;
}
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("OverIndentedFunctionBody"),
        R"(int main() {
        return 0;
        }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("NestedBlocks"),
        R"(void f() {
if (x) {
y();
}
}
)",
        R"(void f() {
    if (x) {
        y();
    }
}
)"
    },
    FormatCase{
        test_case_name("ElseBlockStaysOnClosingBraceLine"),
        R"(void f() {
if (a) {
x();
} else {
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
    FormatCase{
        test_case_name("ClassMembersAndAccessSpecifiers"),
        R"(class Foo {
public:
int x;
private:
void bar();
};
)",
        R"(class Foo {
public:

    int x;

private:

    void bar();
};
)"
    },
    FormatCase{test_case_name("StrayClosingBraceAtTopLevelDoesNotGoNegative"), R"(}
)", R"(}
)"},
    FormatCase{
        test_case_name("StrayAccessSpecifierAtTopLevelStaysAtColumnZero"),
        R"(public:
int x;
)",
        R"(public:
int x;
)"},
    FormatCase{
        test_case_name("MultipleClosingBracesOnOneLineAreDedentedPerLevel"),
        R"(void f() {
if (x) {
y();
}}
)",
        R"(void f() {
    if (x) {
        y();
    }
}
)"
    },
    FormatCase{
        test_case_name("SpaceSeparatedClosingBracesAreDedentedPerLevel"),
        R"(void f() {
if (x) {
y();
} }
)",
        R"(void f() {
    if (x) {
        y();
    }
}
)"
    }
),
::testing::PrintToStringParamName());
