#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"

class FormatterCaseTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterCaseTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(Sources, FormatterCaseTest, ::testing::Values
(
    FormatCase{test_case_name("EmptyInput"), "", ""},
    FormatCase{test_case_name("WhitespaceOnly"), "   \n\t\n  ", ""},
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
    FormatCase{
        test_case_name("NamespaceBody"),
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
        test_case_name("CommentLinesAreIndentedAtCodeDepth"),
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
        test_case_name("MultilineBlockCommentContentIsPreserved"),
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
        test_case_name("MultilineRawStringContentIsPreserved"),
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
        test_case_name("TabIndentationIsNormalizedToSpaces"),
        "int main() {\n\treturn 0;\n}\n",
        R"(int main() {
    return 0;
}
)"
    },
    FormatCase{
        test_case_name("TrailingWhitespaceIsRemoved"),
        "int main() {   \n    return 0;   \n}   \n",
        R"(int main() {
    return 0;
}
)"},
    FormatCase{
        test_case_name("BlankLinesStayEmpty"),
        R"(int main() {

return 0;

}
)",
        R"(int main() {

    return 0;

}
)"
    },
    FormatCase{test_case_name("MissingFinalNewlineIsAdded"), "int x = 1;", R"(int x = 1;
)"},
    FormatCase{
        test_case_name("CrlfLineEndingsAreKeptByDefault"),
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    return 0;\r\n}\r\n"
    },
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
        test_case_name("Utf8TextIsPreserved"),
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
          test_case_name("CrlfBlankLineBecomesEmpty")
        , "int a;\r\n\r\nint b;\r\n"
        , "int a;\r\n\r\nint b;\r\n"
    },
    FormatCase{
        test_case_name("CrlfMultilineStringContentIsPreserved"),
        "int main() {\r\nconst char* s = R\"(a\r\n b\r\n)\";\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    const char* s = R\"(a\r\n b\r\n)\";\r\n    return 0;\r\n}\r\n"
    },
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
        test_case_name("WhitespaceOnlyLineInsideRawStringIsPreserved"),
        "int main() {\nconst char* s = R\"CPP(a\n   \nb)CPP\";\n}\n",
        "int main() {\n    const char* s = R\"CPP(a\n   \nb)CPP\";\n}\n"
    },
    FormatCase{
        test_case_name("TrailingSpacesInsideRawStringOpeningLineArePreserved"),
        "int main() {\nconst char* s = R\"CPP(abc   \nxyz)CPP\";\n}\n",
        "int main() {\n    const char* s = R\"CPP(abc   \nxyz)CPP\";\n}\n"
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
    },
    FormatCase{
        test_case_name("MacroContinuationStartingWithHashKeepsIndent"),
        "#define M(x) \\\n    #x\n",
        "#define M(x) \\\n    #x\n"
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
    },
    FormatCase{
        test_case_name("TrailingLineCommentKeepsCodeIndent"),
        R"(void f() {
int x; // c
}
)",
        R"(void f() {
    int x; // c
}
)"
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
        // Известное ограничение: при несбалансированных скобках в ветках
        // #if/#else tree-sitter восстанавливается эвристически, и первая ветка
        // остаётся без отступа. Поведение закреплено, чтобы изменения были видны.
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
