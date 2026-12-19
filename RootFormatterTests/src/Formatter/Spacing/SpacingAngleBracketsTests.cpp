#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;

class FormatterAngleBracketSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterAngleBracketSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(AngleBracketSpacing, FormatterAngleBracketSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // inside_angle_brackets: true
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("AnglesInsidePadded"),
        make({.inside_angle_brackets = true}),
        R"(std::vector<int> v;
)",
        R"(std::vector< int > v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideSingleSpace"),
        make({.inside_angle_brackets = true}),
        R"(std::vector<  int  > v;
)",
        R"(std::vector< int > v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideNestedPadded"),
        make({.inside_angle_brackets = true}),
        R"(std::vector<std::vector<int>> v;
)",
        R"(std::vector< std::vector< int > > v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideTemplateParameterList"),
        make({.inside_angle_brackets = true}),
        R"(template<typename T> void f();
)",
        R"(template< typename T > void f();
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideFunctionTemplate"),
        make({.inside_angle_brackets = true}),
        R"(foo<bar>(x);
)",
        R"(foo< bar >(x);
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideWithComma"),
        make({.after_comma = true, .inside_angle_brackets = true}),
        R"(std::map<int,int> m;
)",
        R"(std::map< int, int > m;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideKeepsComment"),
        make({.inside_angle_brackets = true}),
        R"(std::vector</*c*/int> v;
)",
        R"(std::vector< /*c*/int > v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideWithOperators"),
        make({.around_operators = true, .inside_angle_brackets = true}),
        R"(std::vector<int> v = a<b;
)",
        R"(std::vector< int > v = a < b;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchComparison"),
        make({.inside_angle_brackets = true}),
        R"(bool r = a < b;
bool s = a < b > c;
)",
        R"(bool r = a < b;
bool s = a < b > c;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchShift"),
        make({.inside_angle_brackets = true}),
        R"(int x = a >> b;
)",
        R"(int x = a >> b;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchInclude"),
        make({.inside_angle_brackets = true}),
        R"(#include <map>
)",
        R"(#include <map>
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchOperatorName"),
        make({.inside_angle_brackets = true}),
        R"(bool operator<(const A& a) const;
)",
        R"(bool operator<(const A& a) const;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchEmpty"),
        make({.inside_angle_brackets = true}),
        R"(template<> struct A;
)",
        R"(template<> struct A;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideDoesNotTouchMultiLine"),
        make({.inside_angle_brackets = true}),
        R"(std::vector<
int
> v;
)",
        R"(std::vector<
int
> v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideCrlfPreserved"),
        make({.inside_angle_brackets = true}),
        "std::vector<int> v;\r\n",
        "std::vector< int > v;\r\n"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_angle_brackets: false
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("AnglesInsideCompacted"),
        make({.inside_angle_brackets = false}),
        R"(std::vector< int > v;
)",
        R"(std::vector<int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideNestedCompacted"),
        make({.inside_angle_brackets = false}),
        R"(std::vector< std::vector< int > > v;
)",
        R"(std::vector<std::vector<int>> v;
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideCompactedTemplateParameterList"),
        make({.inside_angle_brackets = false}),
        R"(template< typename T > void f();
)",
        R"(template<typename T> void f();
)"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideCompactedCrlfPreserved"),
        make({.inside_angle_brackets = false}),
        "std::vector< int > v;\r\n",
        "std::vector<int> v;\r\n"
    },
    FormatSettingsCase{
        test_case_name("AnglesInsideCompactedKeepsDigraphBoundary"),
        make({.inside_angle_brackets = false}),
        R"(std::vector< ::std::string> v;
)",
        R"(std::vector< ::std::string> v;
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // inside_empty_angle_brackets
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("EmptyAnglesSpaced"),
        make({.inside_empty_angle_brackets = true}),
        R"(template<> struct A;
)",
        R"(template< > struct A;
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyAnglesCompacted"),
        make({.inside_empty_angle_brackets = false}),
        R"(template< > struct A;
)",
        R"(template<> struct A;
)"
    },
    FormatSettingsCase{
        test_case_name("EmptyAnglesDoesNotTouchNonEmpty"),
        make({.inside_empty_angle_brackets = true}),
        R"(std::vector<int> v;
)",
        R"(std::vector<int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BothAngleSettingsTogether"),
        make({.inside_angle_brackets = true, .inside_empty_angle_brackets = true}),
        R"(template<> struct A;
std::vector<int> v;
)",
        R"(template< > struct A;
std::vector< int > v;
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // before_angle_brackets
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("BeforeAnglesRemoved"),
        make({.before_angle_brackets = false}),
        R"(std::vector <int> v;
)",
        R"(std::vector<int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesAdded"),
        make({.before_angle_brackets = true}),
        R"(std::vector<int> v;
)",
        R"(std::vector <int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesCollapsedToSingleSpace"),
        make({.before_angle_brackets = true}),
        R"(std::vector   <int> v;
)",
        R"(std::vector <int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesCollapsedToNoSpace"),
        make({.before_angle_brackets = false}),
        R"(std::vector   <int> v;
)",
        R"(std::vector<int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesNestedRemoved"),
        make({.before_angle_brackets = false}),
        R"(std::map <std::vector <int>, int> m;
)",
        R"(std::map<std::vector<int>, int> m;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesTemplateParameterListRemoved"),
        make({.before_angle_brackets = false}),
        R"(template <typename T> void f();
)",
        R"(template<typename T> void f();
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesTemplateParameterListAdded"),
        make({.before_angle_brackets = true}),
        R"(template<typename T> void f();
)",
        R"(template <typename T> void f();
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesEmptyTemplateParameterList"),
        make({.before_angle_brackets = false}),
        R"(template <> struct A;
)",
        R"(template<> struct A;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesFunctionTemplate"),
        make({.before_angle_brackets = false}),
        R"(foo <bar>(x);
)",
        R"(foo<bar>(x);
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesCast"),
        make({.before_angle_brackets = false}),
        R"(auto x = static_cast <int>(y);
)",
        R"(auto x = static_cast<int>(y);
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchComparison"),
        make({.before_angle_brackets = false}),
        R"(bool r = a < b;
)",
        R"(bool r = a < b;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchComparisonChain"),
        make({.before_angle_brackets = false}),
        R"(bool s = a < b > c;
)",
        R"(bool s = a < b > c;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchInclude"),
        make({.before_angle_brackets = true}),
        R"(#include <map>
)",
        R"(#include <map>
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchDefine"),
        make({.before_angle_brackets = false}),
        R"(#define V vector <int>
)",
        R"(#define V vector <int>
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesFormatsIfBody"),
        make({.before_angle_brackets = false}),
        R"(#if X
std::vector <int> v;
#endif
)",
        R"(#if X
std::vector<int> v;
#endif
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchLambdaParameterList"),
        make({.before_angle_brackets = true}),
        R"(auto f = []<typename T>() { };
)",
        R"(auto f = []<typename T>() { };
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchOperatorName"),
        make({.before_angle_brackets = false}),
        R"(bool operator <(const A& a) const;
)",
        R"(bool operator <(const A& a) const;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesDoesNotTouchMultiLine"),
        make({.before_angle_brackets = false}),
        R"(std::vector
<int> v;
)",
        R"(std::vector
<int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesKeepsComment"),
        make({.before_angle_brackets = false}),
        R"(std::vector /*c*/ <int> v;
)",
        R"(std::vector /*c*/ <int> v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesWithInsideAngles"),
        make({.inside_angle_brackets = true, .before_angle_brackets = true}),
        R"(std::vector<int> v;
)",
        R"(std::vector < int > v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesRemovedWithInsideAngles"),
        make({.inside_angle_brackets = true, .before_angle_brackets = false}),
        R"(std::vector <int> v;
)",
        R"(std::vector< int > v;
)"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesCrlfPreserved"),
        make({.before_angle_brackets = false}),
        "std::vector <int> v;\r\n",
        "std::vector<int> v;\r\n"
    },
    FormatSettingsCase{
        test_case_name("BeforeAnglesKeepWhenUnset"),
        make({}),
        R"(std::vector <int> v;
std::vector<int> w;
)",
        R"(std::vector <int> v;
std::vector<int> w;
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // No keys set: keep
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("AnglesKeepWhenUnset"),
        make({}),
        R"(std::vector< int > v;
)",
        R"(std::vector< int > v;
)"
    }
),
::testing::PrintToStringParamName());
