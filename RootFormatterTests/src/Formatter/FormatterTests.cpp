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
    FormatCase{"MissingFinalNewlineIsAdded", "int x = 1;", R"(int x = 1;
)"},
    FormatCase{
        "CrlfLineEndingsAreKeptByDefault",
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    return 0;\r\n}\r\n"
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
    FormatCase{"StrayClosingBraceAtTopLevelDoesNotGoNegative", R"(}
)", R"(}
)"},
    FormatCase{
        "StrayAccessSpecifierAtTopLevelStaysAtColumnZero",
        R"(public:
int x;
)",
        R"(public:
int x;
)"},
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
        , "int a;\r\n\r\nint b;\r\n"
    },
    FormatCase{
        "CrlfMultilineStringContentIsPreserved",
        "int main() {\r\nconst char* s = R\"(a\r\n b\r\n)\";\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    const char* s = R\"(a\r\n b\r\n)\";\r\n    return 0;\r\n}\r\n"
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
    },
    FormatCase{
        "WhitespaceOnlyLineInsideRawStringIsPreserved",
        "int main() {\nconst char* s = R\"CPP(a\n   \nb)CPP\";\n}\n",
        "int main() {\n    const char* s = R\"CPP(a\n   \nb)CPP\";\n}\n"
    },
    FormatCase{
        "TrailingSpacesInsideRawStringOpeningLineArePreserved",
        "int main() {\nconst char* s = R\"CPP(abc   \nxyz)CPP\";\n}\n",
        "int main() {\n    const char* s = R\"CPP(abc   \nxyz)CPP\";\n}\n"
    },
    FormatCase{
        "UnbracedRangeBasedForBodyIsIndented",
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
        "ElseIfChainKeepsSingleIndentLevel",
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
        "SpaceSeparatedClosingBracesAreDedentedPerLevel",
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
        "CaseBlockBodyAndClosingBraceLevels",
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
        "MacroContinuationStartingWithHashKeepsIndent",
        "#define M(x) \\\n    #x\n",
        "#define M(x) \\\n    #x\n"
    },
    FormatCase{
        "ConstructorInitializerListIsIndented",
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
        "WrappedParameterList",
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
        "ClosingParenLineIsDedented",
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
        "TrailingLineCommentKeepsCodeIndent",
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
        "BalancedIfDefBranchesAreIndented",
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
        "UnbalancedIfDefBranchesArePinned",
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
