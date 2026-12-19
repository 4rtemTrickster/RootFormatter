#include <gtest/gtest.h>

#include "Formatter/Spacing/SpacingTestSupport.h"

using SpacingTest::settings;

class FormatterOperatorSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterOperatorSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(OperatorSpacing, FormatterOperatorSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // around_operators: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("OperatorsAroundBinary"),
        settings({.around_operators = true}),
        R"(int x=1+2*3;
)",
        R"(int x = 1 + 2 * 3;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundComparison"),
        settings({.around_operators = true}),
        R"(bool r=a<b&&c>=d;
)",
        R"(bool r = a < b && c >= d;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundAssignment"),
        settings({.around_operators = true}),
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
        settings({.around_operators = true}),
        R"(int y=x?1:2;
)",
        R"(int y = x ? 1 : 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundDefaultArgument"),
        settings({.around_operators = true}),
        R"(void f(int x=0);
)",
        R"(void f(int x = 0);
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAttachUnary"),
        settings({.around_operators = true}),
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
        settings({.around_operators = true}),
        R"(int v=A::b;
p -> x = 1;
)",
        R"(int v = A::b;
p->x = 1;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAlreadyCanonical"),
        settings({.around_operators = true}),
        R"(int x = 1 + 2;
)",
        R"(int x = 1 + 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotJoinLines"),
        settings({.around_operators = true}),
        R"(int x = a +
b;
)",
        R"(int x = a +
b;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotTouchOperatorName"),
        settings({.around_operators = true}),
        R"(std::ostream& operator<<(std::ostream& os, int x);
)",
        R"(std::ostream& operator<<(std::ostream& os, int x);
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundEnumerator"),
        settings({.around_operators = true}),
        R"(enum E { A=1 };
)",
        R"(enum E { A = 1 };
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingFormatsLambdaBody"),
        settings({.around_operators = true}),
        R"(auto f=[=](int x){return x+1;};
)",
        R"(auto f = [=](int x){return x + 1;};
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // around_operators: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("CompactBinary"),
        settings({.around_operators = false}),
        R"(int x = 1 + 2 * 3;
)",
        R"(int x=1+2*3;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsTokenBoundaries"),
        settings({.around_operators = false}),
        R"(int y = a - -b;
)",
        R"(int y=a- -b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsSpacesAroundAngles"),
        settings({.around_operators = false}),
        R"(bool r = a < b;
)",
        R"(bool r=a < b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactTernary"),
        settings({.around_operators = false}),
        R"(int y = x ? 1 : 2;
)",
        R"(int y=x?1:2;
)"
    },
    FormatSettingsCase{
        test_case_name("WordOperatorsKeepSpaces"),
        settings({.around_operators = true}),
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
        settings({.around_operators = false}),
        R"(bool d = a and b;
bool e = a or b;
)",
        R"(bool d=a and b;
bool e=a or b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsPointerToMember"),
        settings({.around_operators = false}),
        R"(auto x = p -> * q;
)",
        R"(auto x=p-> * q;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsNumberMemberAccess"),
        settings({.around_operators = false}),
        R"(auto y = 1 . foo();
)",
        R"(auto y=1 .foo();
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsIncrementBoundary"),
        settings({.around_operators = false}),
        R"(int x = a + +b;
)",
        R"(int x=a+ +b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsDivideDerefBoundary"),
        settings({.around_operators = false}),
        R"(int x = a / *b;
)",
        R"(int x=a/ *b;
)"
    }
),
::testing::PrintToStringParamName());
