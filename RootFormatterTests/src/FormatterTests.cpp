#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include "Formatter/Formatter.h"
#include "TestPrint.h"

namespace
{

/// База тестов форматтера: добавляет общий хелпер format_source к любому базовому классу gtest.
template <typename Base>
class FormatterTestSupport : public Base
{
protected:
    std::string format_source(const std::string& source)
    {
        Formatter formatter;
        return formatter.format(source);
    }
};

/// База для непараметризованных тестов форматтера.
using FormatterTestBase = FormatterTestSupport<::testing::Test>;

/// База для параметризованных тестов форматтера.
template <typename Param>
using FormatterParamTest = FormatterTestSupport<::testing::TestWithParam<Param>>;

struct FormatCase
{
    test_case_name name;
    std::string input;
    std::string expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatCase)

struct FormatSettingsCase
{
    test_case_name name;
    Settings settings;
    std::string input;
    std::string expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatSettingsCase)

}  // namespace

class FormatterCaseTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterCaseTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    EXPECT_EQ(param.expected, format_source(param.input));
}

INSTANTIATE_TEST_SUITE_P(Sources, FormatterCaseTest, ::testing::Values
(
    FormatCase{"EmptyInput", "", ""},
    FormatCase{"WhitespaceOnly", "   \n\t\n  ", ""},
    FormatCase{
        "AlreadyFormatted",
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
        "UnderIndentedFunctionBody",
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
        "OverIndentedFunctionBody",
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
        "NestedBlocks",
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
        "ElseBlockStaysOnClosingBraceLine",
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
        "ClassMembersAndAccessSpecifiers",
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
    FormatCase{
        "NamespaceBody",
        R"(namespace ns {
int x;
}
)",
        R"(namespace ns {
    int x;
}
)"
    },
    FormatCase{
        "PreprocessorDirectivesStayAtColumnZero",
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
        "CommentLinesAreIndentedAtCodeDepth",
        R"(int main() {
// comment
return 0;
}
)",
        R"(int main() {
    // comment
    return 0;
}
)"
    },
    FormatCase{
        "MultilineBlockCommentContentIsPreserved",
        R"(int main() {
/* a
  b */
return 0;
}
)",
        R"(int main() {
    /* a
  b */
    return 0;
}
)"
    },
    FormatCase{
        "MultilineRawStringContentIsPreserved",
        R"CPP(int main() {
const char* s = R"(hello
  world
)";
return 0;
}
)CPP",
        R"CPP(int main() {
    const char* s = R"(hello
  world
)";
    return 0;
}
)CPP"
    },
    FormatCase{
        "TabIndentationIsNormalizedToSpaces",
        "int main() {\n\treturn 0;\n}\n",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        "TrailingWhitespaceIsRemoved",
        "int main() {   \n    return 0;   \n}   \n",
        R"(int main() {
    return 0;
}
)"},
    FormatCase{
        "BlankLinesStayEmpty",
        R"(int main() {

return 0;

}
)",
        R"(int main() {

    return 0;

}
)"
    },
    FormatCase{"MissingFinalNewlineIsAdded", "int x = 1;", "int x = 1;\n"},
    FormatCase{
        "CrlfLineEndingsAreNormalized",
        "int main() {\r\nreturn 0;\r\n}\r\n",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        "WrappedCallArgumentsGetContinuationIndent",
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
        "MultilineInitializerListIsIndentedAndClosesAtStatementLevel",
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
        "LambdaBodyAndClosingLineAreIndented",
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
    FormatCase{"StrayClosingBraceAtTopLevelDoesNotGoNegative", "}\n", "}\n"},
    FormatCase{
        "StrayAccessSpecifierAtTopLevelStaysAtColumnZero",
        "public:\nint x;\n",
        "public:\nint x;\n"},
    FormatCase{
        "Utf8TextIsPreserved",
        R"(int main() {
// комментарий
return 0;
}
)",
        R"(int main() {
    // комментарий
    return 0;
}
)"
    },
    FormatCase{
          "CrlfBlankLineBecomesEmpty"
        , "int a;\r\n\r\nint b;\r\n"
        , R"(int a;

int b;
)"
    },
    FormatCase{
        "CrlfMultilineStringContentIsPreserved",
        "int main() {\r\nconst char* s = R\"(a\r\n b\r\n)\";\r\nreturn 0;\r\n}\r\n",
        R"CPP(int main() {
    const char* s = R"(a
 b
)";
    return 0;
}
)CPP"
    },
    FormatCase{
        "MultipleClosingBracesOnOneLineAreDedentedPerLevel",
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
        "MacroContinuationLinesArePreserved",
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
        "SwitchCaseLabelsAndBodiesAreIndented",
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
        "UnbracedIfElseBodiesAreIndented",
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
        "TernaryContinuationLinesAreIndented",
        R"(int x = condition
? value
: other;
)",
        R"(int x = condition
    ? value
    : other;
)"
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterSettingsTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterSettingsTest, FormatsWithSettings)
{
    Formatter formatter(GetParam().settings);

    EXPECT_EQ(GetParam().expected, formatter.format(GetParam().input));
}

INSTANTIATE_TEST_SUITE_P(Configured, FormatterSettingsTest, ::testing::Values
(
    FormatSettingsCase{
        "IndentWidthIsRespected",
        Settings(IndentStyle::Spaces, 2),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        R"(int main() {
  if (x) {
    return 0;
  }
}
)"
    },
    FormatSettingsCase{
        "TabIndentStyleUsesTabs",
        Settings(IndentStyle::Tabs, 4),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    },
    FormatSettingsCase{
        "AllmanFunctionBody",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "int main() {\nreturn 0;\n}\n",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "AllmanIfElse",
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
        "AllmanClassInNamespace",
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
        "AllmanDoWhile",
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
        "AllmanTryCatch",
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
        "AttachFromAllman",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "int main()\n{\nreturn 0;\n}\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "AttachIfElse",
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
        "AttachDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "do\n{\nx();\n}\nwhile (x);\n",
        "do {\n    x();\n} while (x);\n"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinPlainWhileLoop",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "if (x)\n{\n}\nwhile (y)\n{\n}\n",
        "if (x) {\n}\nwhile (y) {\n}\n"
    },
    FormatSettingsCase{
        "LeaveKeepsBraceLayout",
        Settings{},
        "int main()\n{\n    return 0;\n}\n",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "SingleLineAttachFunction",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "int main() { return 0; }\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "SingleLineAllmanFunction",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        "int main() { return 0; }\n",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "SingleLineAttachIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "void f() { if (a) { x(); } else { y(); } }\n",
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
        "SingleLineAllmanIfElse",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        "void f() { if (a) { x(); } else { y(); } }\n",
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
        "SingleLineAttachJoinsElseFromNextLine",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "if (x) { y(); }\nelse { z(); }\n",
        "if (x) {\n    y();\n} else {\n    z();\n}\n"
    },
    FormatSettingsCase{
        "AllmanDoesNotTouchInitializerList",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "void f() {\nstd::vector<int> v = {1, 2};\n}\n",
        "void f()\n{\n    std::vector<int> v = {1, 2};\n}\n"
    },
    FormatSettingsCase{
        "AllmanDoesNotTouchStringAndCommentBraces",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "void f() {\nconst char* s = \"if (x) {\";\n// if (x) {\n}\n",
        "void f()\n{\n    const char* s = \"if (x) {\";\n    // if (x) {\n}\n"
    },
    FormatSettingsCase{
        "AllmanDoesNotTouchMacroBraces",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "#define MACRO(x) { x; }\nvoid f() {\n}\n",
        "#define MACRO(x) { x; }\nvoid f()\n{\n}\n"
    },
    FormatSettingsCase{
        "SingleLineAttachDoesNotExpandEmptyBlock",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "void f() {}\n",
        "void f() {}\n"
    },
    FormatSettingsCase{
        "AllmanCrlfInput",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman),
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "AttachCrlfInput",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "int main()\r\n{\r\nreturn 0;\r\n}\r\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinBraceIntoMacroContinuation",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "#define M(x) \\\n    foo(x)\n{\n}\n",
        "#define M(x) \\\n    foo(x)\n{\n}\n"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinAfterLineSplice",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "void f() \\\n{\n}\n",
        "void f() \\\n{\n}\n"
    },
    FormatSettingsCase{
        "AttachDoesNotJoinAfterMultilineBlockComment",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "void f() /* multi\n   middle */\n{\n}\n",
        "void f() /* multi\n   middle */\n{\n}\n"
    },
    FormatSettingsCase{
        "AttachJoinsHeaderEndingWithStringContainingSlashes",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach),
        "void f(const char* s = \"http://x\")\n{\n}\n",
        "void f(const char* s = \"http://x\") {\n}\n"
    },
    FormatSettingsCase{
        "SingleLineAttachEnum",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "enum E { A, B };\n",
        "enum E {\n    A, B\n};\n"
    },
    FormatSettingsCase{
        "SingleLineAttachStruct",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "struct S { int x; };\n",
        "struct S {\n    int x;\n};\n"
    },
    FormatSettingsCase{
        "SingleLineAttachDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach),
        "do { x(); } while (y);\n",
        "do {\n    x();\n} while (y);\n"
    },
    FormatSettingsCase{
        "SingleLineAllmanDoWhile",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman),
        "do { x(); } while (y);\n",
        "do\n{\n    x();\n}\nwhile (y);\n"
    },
    FormatSettingsCase{
        "BothBraceParametersConvergeToAllman",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Attach),
        "if (a) { x(); } else { y(); }\n",
        "if (a)\n{\n    x();\n}\nelse\n{\n    y();\n}\n"
    },
    FormatSettingsCase{
        "BothBraceParametersConvergeToAttach",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Allman),
        "if (a) { x(); } else { y(); }\n",
        "if (a) {\n    x();\n} else {\n    y();\n}\n"
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct SettingsCase
{
    test_case_name name;
    Settings settings;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(SettingsCase)

class FormatterSettingsAccessorTest : public FormatterParamTest<SettingsCase> {};

TEST_P(FormatterSettingsAccessorTest, ReturnsConstructedSettings)
{
    const Formatter formatter(GetParam().settings);

    EXPECT_EQ(formatter.settings(), GetParam().settings);
}

INSTANTIATE_TEST_SUITE_P(Values, FormatterSettingsAccessorTest, ::testing::Values
(
      SettingsCase{"Default",           Settings{}}
    , SettingsCase{"TabsWidthTwo",      Settings(IndentStyle::Tabs, 2)}
    , SettingsCase{"SpacesWidthEight",  Settings(IndentStyle::Spaces, 8)}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct MalformedInputCase
{
    test_case_name name;
    std::string input;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(MalformedInputCase)

class FormatterMalformedInputTest : public FormatterParamTest<MalformedInputCase> {};

TEST_P(FormatterMalformedInputTest, DoesNotThrow)
{
    EXPECT_NO_THROW(format_source(GetParam().input));
}

INSTANTIATE_TEST_SUITE_P(Malformed, FormatterMalformedInputTest, ::testing::Values
(
      MalformedInputCase{"MissingClosingBrace", R"(int main() {
return 0;
)"}
    , MalformedInputCase{"MissingInitializer", "int x = ;\n"}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct IdempotencyCase
{
    test_case_name name;
    std::string input;
    Settings settings;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(IdempotencyCase)

class FormatterIdempotencyTest : public FormatterParamTest<IdempotencyCase> {};

TEST_P(FormatterIdempotencyTest, SecondPassIsUnchanged)
{
    Formatter formatter(GetParam().settings);

    const std::string once = formatter.format(GetParam().input);

    EXPECT_EQ(once, formatter.format(once));
}

INSTANTIATE_TEST_SUITE_P(Inputs, FormatterIdempotencyTest, ::testing::Values
(
      IdempotencyCase{"NestedIfBlocks", R"(int main() {
  if (x) {
return 1;
}
}
)"}
    , IdempotencyCase{"SwitchCase", R"(void f() {
switch (x) {
case 1:
foo();
}
}
)"}
    , IdempotencyCase{"BraceStyleAllman", "int main() {\nif (x) {\ny();\n}\n}\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman)}
    , IdempotencyCase{"BraceStyleAttach", "int main()\n{\n    if (x)\n    {\n        y();\n    }\n}\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach)}
    , IdempotencyCase{"SingleLineAttach", "int main() { return 0; }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach)}
    , IdempotencyCase{"SingleLineAllman", "int main() { return 0; }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman)}
    , IdempotencyCase{"BothParametersAllmanAttach", "if (a) { x(); } else { y(); }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Attach)}
    , IdempotencyCase{"BothParametersAttachAllman", "if (a) { x(); } else { y(); }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Allman)}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterLargeInputTest : public FormatterTestBase {};
class FormatterDeepNestingTest : public FormatterTestBase {};

TEST_F(FormatterLargeInputTest, LargeInputIsFormattedConsistently)
{
    constexpr int FUNCTION_COUNT = 500;

    std::string input;
    std::string expected;

    for (int i = 0; i < FUNCTION_COUNT; ++i)
    {
        const std::string index = std::to_string(i);
        input += "int f" + index + "() {\nreturn " + index + ";\n}\n";
        expected += "int f" + index + "() {\n    return " + index + ";\n}\n";
    }

    EXPECT_EQ(expected, format_source(input));
}

TEST_F(FormatterLargeInputTest, LargeInputFormatsInReasonableTime)
{
    constexpr int FUNCTION_COUNT = 3000;
    constexpr long long TIME_BUDGET_MS = 15000;

    std::string input;
    for (int i = 0; i < FUNCTION_COUNT; ++i)
    {
        const std::string index = std::to_string(i);
        input += "int f" + index + "() {\nreturn " + index + ";\n}\n";
    }

    const auto start = std::chrono::steady_clock::now();
    (void)format_source(input);
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    EXPECT_LT(elapsed_ms, TIME_BUDGET_MS);
}

TEST_F(FormatterDeepNestingTest, DeeplyNestedInputDoesNotOverflowStack)
{
    constexpr int DEPTH = 20000;

    std::string input = "int x = ";
    input += std::string(DEPTH, '(');
    input += "1";
    input += std::string(DEPTH, ')');
    input += ";\n";

    EXPECT_NO_THROW(format_source(input));
}

