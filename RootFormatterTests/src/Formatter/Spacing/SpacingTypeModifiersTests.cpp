#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterTypeModifierSpacingTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterTypeModifierSpacingTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(TypeModifierSpacing, FormatterTypeModifierSpacingTest, ::testing::Values
(
    //////////////////////////////////////////////////////////////////////////
    // Variables: variable and field declarations, range-for bindings.
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("VariablesLeft"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int & r = x;
int * p = q;
int * & chain = r;
)",
        R"(int& r = x;
int* p = q;
int*& chain = r;
)"
    },
    FormatSettingsCase{
        test_case_name("VariablesMiddle"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Middle}}),
        R"(int& r = x;
int* p = q;
int*& chain = r;
)",
        R"(int & r = x;
int * p = q;
int *& chain = r;
)"
    },
    FormatSettingsCase{
        test_case_name("VariablesRight"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Right}}),
        R"(int & r = x;
int * p = q;
int * & chain = r;
)",
        R"(int &r = x;
int *p = q;
int *&chain = r;
)"
    },
    FormatSettingsCase{
        test_case_name("VariablesKeep"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Keep}}),
        R"(int& a = x;
int & b = y;
int   *   c = z;
)",
        R"(int& a = x;
int & b = y;
int   *   c = z;
)"
    },
    FormatSettingsCase{
        test_case_name("FieldsAndRangeForLeft"),
        make_active({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(struct S {
    int & r;
    int * p;
};
for (auto && e : v) {
    use(e);
}
)",
        R"(struct S {
    int& r;
    int* p;
};

for (auto&& e : v) {
    use(e);
}
)"
    },
    FormatSettingsCase{
        test_case_name("QualifierLeft"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int * const p = q;
)",
        R"(int* const p = q;
)"
    },
    FormatSettingsCase{
        test_case_name("QualifierMiddle"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Middle}}),
        R"(int* const p = q;
)",
        R"(int * const p = q;
)"
    },
    FormatSettingsCase{
        test_case_name("QualifierRight"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Right}}),
        R"(int * const p = q;
)",
        R"(int *const p = q;
)"
    },
    FormatSettingsCase{
        test_case_name("QualifiedChainRight"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Right}}),
        R"(char * const * p;
)",
        R"(char *const *p;
)"
    },
    FormatSettingsCase{
        test_case_name("FunctionPointerVariableStaysAttached"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Middle}}),
        R"(int (*fp)(int);
)",
        R"(int (*fp)(int);
)"
    },
    FormatSettingsCase{
        test_case_name("MultipleDeclaratorsLeft"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int * a, * b;
)",
        R"(int* a, *b;
)"
    },
    FormatSettingsCase{
        test_case_name("TemplateArgumentCloserLeft"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(std::vector<int *> v;
)",
        R"(std::vector<int*> v;
)"
    },
    FormatSettingsCase{
        test_case_name("MultipleDeclaratorsMiddle"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Middle}}),
        R"(int * a, * b;
)",
        R"(int * a, *b;
)"
    },
    FormatSettingsCase{
        test_case_name("MultipleDeclaratorsRight"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Right}}),
        R"(int * a, * b;
)",
        R"(int *a, *b;
)"
    },
    FormatSettingsCase{
        test_case_name("RvalueReferenceMiddle"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Middle}}),
        R"(int&& r = x;
)",
        R"(int && r = x;
)"
    },
    FormatSettingsCase{
        test_case_name("RvalueReferenceRight"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Right}}),
        R"(int && r = x;
)",
        R"(int &&r = x;
)"
    },
    FormatSettingsCase{
        test_case_name("CastAndSizeofInsideDeclarationAreNotTouched"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int y = (int &) x;
int n = sizeof(int *);
)",
        R"(int y = (int &) x;
int n = sizeof(int *);
)"
    },
    FormatSettingsCase{
        test_case_name("NestedLambdaDefaultArgumentIsVariable"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left, .parameters = TypeModifierSpacing::Right}}),
        R"(void f(int & x = [] { int & y = z; return y; }());
)",
        R"(void f(int &x = [] { int& y = z; return y; }());
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // Parameters: function, lambda and template parameters.
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ParametersLeft"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Left}}),
        R"(void f(int & x, char * p);
)",
        R"(void f(int& x, char* p);
)"
    },
    FormatSettingsCase{
        test_case_name("ParametersMiddle"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Middle}}),
        R"(void f(int& x);
)",
        R"(void f(int & x);
)"
    },
    FormatSettingsCase{
        test_case_name("ParametersRight"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Right}}),
        R"(void f(int & x);
)",
        R"(void f(int &x);
)"
    },
    FormatSettingsCase{
        test_case_name("LambdaParameterLeft"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Left}}),
        R"(auto l = [](const T & t) { return t; };
)",
        R"(auto l = [](const T& t) { return t; };
)"
    },
    FormatSettingsCase{
        test_case_name("TemplateParameterRight"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Right}}),
        R"(template <typename T, T & N>
void f();
)",
        R"(template <typename T, T &N>
void f();
)"
    },
    FormatSettingsCase{
        test_case_name("AbstractParameterLeft"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Left}}),
        R"(void f(int &);
)",
        R"(void f(int&);
)"
    },
    FormatSettingsCase{
        test_case_name("AbstractParameterMiddle"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Middle}}),
        R"(void f(int&);
)",
        R"(void f(int &);
)"
    },
    FormatSettingsCase{
        test_case_name("ParameterChainMiddle"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Middle}}),
        R"(void f(char * & p);
)",
        R"(void f(char *& p);
)"
    },
    FormatSettingsCase{
        test_case_name("FunctionPointerParameterLeft"),
        make({.type_modifiers = {.parameters = TypeModifierSpacing::Left}}),
        R"(void f(int (* cb)(int &));
)",
        R"(void f(int (*cb)(int&));
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // ReturnType: function and method return types.
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("ReturnTypeLeft"),
        make_active({.type_modifiers = {.return_type = TypeModifierSpacing::Left}}),
        R"(int & f();
int * g();
)",
        R"(int& f();

int* g();
)"
    },
    FormatSettingsCase{
        test_case_name("ReturnTypeMiddle"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Middle}}),
        R"(int& f();
)",
        R"(int & f();
)"
    },
    FormatSettingsCase{
        test_case_name("ReturnTypeRight"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Right}}),
        R"(int& f();
)",
        R"(int &f();
)"
    },
    FormatSettingsCase{
        test_case_name("ReturnTypeDefinitionLeft"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Left}}),
        R"(int & f() {
    return x;
}
)",
        R"(int& f() {
    return x;
}
)"
    },
    FormatSettingsCase{
        test_case_name("TrailingReturnLeft"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Left}}),
        R"(auto f() -> int &;
)",
        R"(auto f() -> int&;
)"
    },
    FormatSettingsCase{
        test_case_name("MemberFunctionReturnTypeLeft"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Left}}),
        R"(int & S::f() {
    return x;
}
)",
        R"(int& S::f() {
    return x;
}
)"
    },
    FormatSettingsCase{
        test_case_name("ConversionOperatorReturnType"),
        make({.type_modifiers = {.return_type = TypeModifierSpacing::Left}}),
        R"(struct S {
    operator int &();
};
)",
        R"(struct S {
    operator int&();
};
)"
    },

    //////////////////////////////////////////////////////////////////////////
    // Keep, preservation and interaction with other passes.
    //////////////////////////////////////////////////////////////////////////
    FormatSettingsCase{
        test_case_name("KeepByDefault"),
        make_active(),
        R"(int & a = x;
void f(int& b);
int *& c = y;
)",
        R"(int & a = x;

void f(int& b);

int *& c = y;
)"
    },
    FormatSettingsCase{
        test_case_name("OnlyVariablesConfigured"),
        make_active({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int & a = x;
void f(int & b);
int & g();
)",
        R"(int& a = x;

void f(int & b);

int & g();
)"
    },
    FormatSettingsCase{
        test_case_name("StringsAndCommentsAreNotTouched"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int & x; // int & y
const char * s = "int & z";
)",
        R"(int& x; // int & y
const char* s = "int & z";
)"
    },
    FormatSettingsCase{
        test_case_name("PreprocessorIsNotTouched"),
        make({.type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(#define REF int & x
int & y;
)",
        R"(#define REF int & x
int& y;
)"
    },
    FormatSettingsCase{
        test_case_name("AroundOperatorsAndTypeModifiersCompose"),
        make({.around_operators = true, .type_modifiers = {.variables = TypeModifierSpacing::Left}}),
        R"(int & r = x+1;
)",
        R"(int& r = x + 1;
)"
    },
    FormatSettingsCase{
        test_case_name("AfterCommaAndTypeModifiersCompose"),
        make({.after_comma = true, .type_modifiers = {.parameters = TypeModifierSpacing::Right}}),
        R"(void f(int& a,int& b);
)",
        R"(void f(int &a, int &b);
)"
    },
    FormatSettingsCase{
        test_case_name("InsideParenthesesAndTypeModifiersCompose"),
        make({.inside_parentheses = true, .type_modifiers = {.parameters = TypeModifierSpacing::Left}}),
        R"(void f(int & x);
)",
        R"(void f( int& x );
)"
    }
),
::testing::PrintToStringParamName());
