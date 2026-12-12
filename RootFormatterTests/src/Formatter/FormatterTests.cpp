#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"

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
    FormatCase{"MissingFinalNewlineIsAdded", "int x = 1;", R"(int x = 1;
)"},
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
