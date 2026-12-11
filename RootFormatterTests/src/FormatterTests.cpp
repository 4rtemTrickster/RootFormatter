#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include "Formatter/Formatter.h"
#include "TestPrint.h"

namespace
{

std::string format_source(const std::string& source)
{
    Formatter formatter;
    return formatter.format(source);
}

struct FormatCase
{
    std::string name;
    std::string input;
    std::string expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatCase)

struct FormatSettingsCase
{
    std::string name;
    Settings settings;
    std::string input;
    std::string expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatSettingsCase)

}  // namespace

class FormatterCaseTest : public ::testing::TestWithParam<FormatCase> {};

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
[](const ::testing::TestParamInfo<FormatCase>& info)
{
    return info.param.name;
});

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterSettingsTest : public ::testing::TestWithParam<FormatSettingsCase> {};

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
    }
),
[](const ::testing::TestParamInfo<FormatSettingsCase>& info)
{
    return info.param.name;
});

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterSettingsAccessorTest : public ::testing::TestWithParam<Settings> {};

TEST_P(FormatterSettingsAccessorTest, ReturnsConstructedSettings)
{
    const Formatter formatter(GetParam());

    EXPECT_EQ(formatter.settings(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(Values, FormatterSettingsAccessorTest, ::testing::Values
(
    Settings{},
    Settings(IndentStyle::Tabs, 2),
    Settings(IndentStyle::Spaces, 8))
);

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterMalformedInputTest : public ::testing::TestWithParam<std::string> {};

TEST_P(FormatterMalformedInputTest, DoesNotThrow)
{
    EXPECT_NO_THROW(format_source(GetParam()));
}

INSTANTIATE_TEST_SUITE_P(Malformed, FormatterMalformedInputTest, ::testing::Values
(
    R"(int main() {
return 0;
)",
    "int x = ;\n"
));

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterIdempotencyTest : public ::testing::TestWithParam<std::string> {};

TEST_P(FormatterIdempotencyTest, SecondPassIsUnchanged)
{
    const std::string once = format_source(GetParam());

    EXPECT_EQ(once, format_source(once));
}

INSTANTIATE_TEST_SUITE_P(Inputs, FormatterIdempotencyTest, ::testing::Values
(
    R"(int main() {
  if (x) {
return 1;
}
}
)",
    R"(void f() {
switch (x) {
case 1:
foo();
}
}
)"
));

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TEST(FormatterLargeInputTest, LargeInputIsFormattedConsistently)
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

TEST(FormatterLargeInputTest, LargeInputFormatsInReasonableTime)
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

TEST(FormatterDeepNestingTest, DeeplyNestedInputDoesNotOverflowStack)
{
    constexpr int DEPTH = 20000;

    std::string input = "int x = ";
    input += std::string(DEPTH, '(');
    input += "1";
    input += std::string(DEPTH, ')');
    input += ";\n";

    EXPECT_NO_THROW(format_source(input));
}

