#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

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
        make({.around_operators = true}),
        R"(int x=1+2*3;
)",
        R"(int x = 1 + 2 * 3;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundComparison"),
        make({.around_operators = true}),
        R"(bool r=a<b&&c>=d;
)",
        R"(bool r = a < b && c >= d;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundAssignment"),
        make_active({.around_operators = true}),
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
        make({.around_operators = true}),
        R"(int y=x?1:2;
)",
        R"(int y = x ? 1 : 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundDefaultArgument"),
        make({.around_operators = true}),
        R"(void f(int x=0);
)",
        R"(void f(int x = 0);
)"
    },
    FormatSettingsCase{
        // The default argument node starts inside the space before '{}'
        // (a missing child), so the gap after '=' must be normalized, not extended.
        test_case_name("OperatorsAroundBracedDefaultArgument"),
        make({.around_operators = true}),
        R"(void f(S s = {});
)",
        R"(void f(S s = {});
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAttachUnary"),
        make({.around_operators = true}),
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
        make({.around_operators = true}),
        R"(int v=A::b;
p -> x = 1;
)",
        R"(int v = A::b;
p->x = 1;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAlreadyCanonical"),
        make({.around_operators = true}),
        R"(int x = 1 + 2;
)",
        R"(int x = 1 + 2;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotJoinLines"),
        make({.around_operators = true}),
        R"(int x = a +
b;
)",
        R"(int x = a +
b;
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsDoNotTouchOperatorName"),
        make({.around_operators = true}),
        R"(std::ostream& operator<<(std::ostream& os, int x);
)",
        R"(std::ostream& operator<<(std::ostream& os, int x);
)"
    },
    FormatSettingsCase{
        test_case_name("OperatorsAroundEnumerator"),
        make({.around_operators = true}),
        R"(enum E { A=1 };
)",
        R"(enum E { A = 1 };
)"
    },
    FormatSettingsCase{
        test_case_name("SpacingFormatsLambdaBody"),
        make({.around_operators = true}),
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
        make({.around_operators = false}),
        R"(int x = 1 + 2 * 3;
)",
        R"(int x=1+2*3;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsTokenBoundaries"),
        make({.around_operators = false}),
        R"(int y = a - -b;
)",
        R"(int y=a- -b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsSpacesAroundAngles"),
        make({.around_operators = false}),
        R"(bool r = a < b;
)",
        R"(bool r=a < b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactTernary"),
        make({.around_operators = false}),
        R"(int y = x ? 1 : 2;
)",
        R"(int y=x?1:2;
)"
    },
    FormatSettingsCase{
        test_case_name("WordOperatorsKeepSpaces"),
        make_active({.around_operators = true}),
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
        make({.around_operators = false}),
        R"(bool d = a and b;
bool e = a or b;
)",
        R"(bool d=a and b;
bool e=a or b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsPointerToMember"),
        make({.around_operators = false}),
        R"(auto x = p -> * q;
)",
        R"(auto x=p-> * q;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsNumberMemberAccess"),
        make({.around_operators = false}),
        R"(auto y = 1 . foo();
)",
        R"(auto y=1 .foo();
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsIncrementBoundary"),
        make({.around_operators = false}),
        R"(int x = a + +b;
)",
        R"(int x=a+ +b;
)"
    },
    FormatSettingsCase{
        test_case_name("CompactKeepsDivideDerefBoundary"),
        make({.around_operators = false}),
        R"(int x = a / *b;
)",
        R"(int x=a/ *b;
)"
    }
),
::testing::PrintToStringParamName());
