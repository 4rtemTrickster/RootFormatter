#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include "Formatter/Formatter.h"

namespace
{

std::string format_source(const std::string& source)
{
    Formatter formatter;
    return formatter.format(source);
}

}  // namespace

TEST(FormatterTest, EmptyInputReturnsEmpty)
{
    EXPECT_EQ("", format_source(""));
}

TEST(FormatterTest, WhitespaceOnlyInputReturnsEmpty)
{
    EXPECT_EQ("", format_source("   \n\t\n  "));
}

TEST(FormatterTest, AlreadyFormattedCodeIsUnchanged)
{
    const std::string source =
        "#include <iostream>\n"
        "\n"
        "int main() {\n"
        "    std::cout << \"Hello, World!\" << std::endl;\n"
        "    return 0;\n"
        "}\n";

    EXPECT_EQ(source, format_source(source));
}

TEST(FormatterTest, UnderIndentedFunctionBodyIsIndented)
{
    EXPECT_EQ(
        "int main() {\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\nreturn 0;\n}\n"));
}

TEST(FormatterTest, OverIndentedFunctionBodyIsDedented)
{
    EXPECT_EQ(
        "int main() {\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\n        return 0;\n        }\n"));
}

TEST(FormatterTest, NestedBlocksAreIndentedPerLevel)
{
    const std::string input =
        "void f() {\n"
        "if (x) {\n"
        "y();\n"
        "}\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    if (x) {\n"
        "        y();\n"
        "    }\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, ElseBlockStaysOnClosingBraceLine)
{
    const std::string input =
        "void f() {\n"
        "if (a) {\n"
        "x();\n"
        "} else {\n"
        "y();\n"
        "}\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    if (a) {\n"
        "        x();\n"
        "    } else {\n"
        "        y();\n"
        "    }\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, ClassMembersAreIndentedAndAccessSpecifiersDedent)
{
    const std::string input =
        "class Foo {\n"
        "public:\n"
        "int x;\n"
        "private:\n"
        "void bar();\n"
        "};\n";
    const std::string expected =
        "class Foo {\n"
        "public:\n"
        "    int x;\n"
        "private:\n"
        "    void bar();\n"
        "};\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, NamespaceBodyIsIndented)
{
    EXPECT_EQ(
        "namespace ns {\n"
        "    int x;\n"
        "}\n",
        format_source("namespace ns {\nint x;\n}\n"));
}

TEST(FormatterTest, PreprocessorDirectivesStayAtColumnZero)
{
    const std::string input =
        "int main() {\n"
        "  #ifdef _WIN32\n"
        "return 0;\n"
        "  #endif\n"
        "}\n";
    const std::string expected =
        "int main() {\n"
        "#ifdef _WIN32\n"
        "    return 0;\n"
        "#endif\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, CommentLinesAreIndentedAtCodeDepth)
{
    EXPECT_EQ(
        "int main() {\n"
        "    // comment\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\n// comment\nreturn 0;\n}\n"));
}

TEST(FormatterTest, MultilineBlockCommentContentIsPreserved)
{
    EXPECT_EQ(
        "int main() {\n"
        "    /* a\n"
        "  b */\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\n/* a\n  b */\nreturn 0;\n}\n"));
}

TEST(FormatterTest, MultilineRawStringContentIsPreserved)
{
    const std::string input =
        "int main() {\n"
        "const char* s = R\"(hello\n"
        "  world\n"
        ")\";\n"
        "return 0;\n"
        "}\n";
    const std::string expected =
        "int main() {\n"
        "    const char* s = R\"(hello\n"
        "  world\n"
        ")\";\n"
        "    return 0;\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, TabIndentationIsNormalizedToSpaces)
{
    EXPECT_EQ(
        "int main() {\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\n\treturn 0;\n}\n"));
}

TEST(FormatterTest, TrailingWhitespaceIsRemoved)
{
    EXPECT_EQ(
        "int main() {\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {   \n    return 0;   \n}   \n"));
}

TEST(FormatterTest, BlankLinesStayEmpty)
{
    EXPECT_EQ(
        "int main() {\n"
        "\n"
        "    return 0;\n"
        "\n"
        "}\n",
        format_source("int main() {\n\nreturn 0;\n\n}\n"));
}

TEST(FormatterTest, MissingFinalNewlineIsAdded)
{
    EXPECT_EQ("int x = 1;\n", format_source("int x = 1;"));
}

TEST(FormatterTest, CrlfLineEndingsAreNormalized)
{
    EXPECT_EQ(
        "int main() {\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\r\nreturn 0;\r\n}\r\n"));
}

TEST(FormatterTest, WrappedCallArgumentsGetContinuationIndent)
{
    const std::string input =
        "void f() {\n"
        "foo(\n"
        "a,\n"
        "b);\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    foo(\n"
        "        a,\n"
        "        b);\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, MultilineInitializerListIsIndentedAndClosesAtStatementLevel)
{
    const std::string input =
        "void f() {\n"
        "std::vector<int> v = {\n"
        "1,\n"
        "2\n"
        "};\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    std::vector<int> v = {\n"
        "        1,\n"
        "        2\n"
        "    };\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, IndentWidthSettingIsRespected)
{
    Formatter formatter(Settings(IndentStyle::Spaces, 2));

    EXPECT_EQ(
        "int main() {\n"
        "  if (x) {\n"
        "    return 0;\n"
        "  }\n"
        "}\n",
        formatter.format("int main() {\nif (x) {\nreturn 0;\n}\n}\n"));
}

TEST(FormatterTest, TabIndentStyleUsesTabs)
{
    Formatter formatter(Settings(IndentStyle::Tabs, 4));

    EXPECT_EQ(
        "int main() {\n"
        "\tif (x) {\n"
        "\t\treturn 0;\n"
        "\t}\n"
        "}\n",
        formatter.format("int main() {\nif (x) {\nreturn 0;\n}\n}\n"));
}

TEST(FormatterTest, SettingsAccessorReturnsConstructedSettings)
{
    const Formatter formatter(Settings(IndentStyle::Tabs, 2));

    EXPECT_EQ(IndentStyle::Tabs, formatter.settings().indent_style());
    EXPECT_EQ(2u, formatter.settings().indent_width());
}

TEST(FormatterTest, LambdaBodyAndClosingLineAreIndented)
{
    const std::string input =
        "void f() {\n"
        "foo([] {\n"
        "bar();\n"
        "});\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    foo([] {\n"
        "        bar();\n"
        "    });\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, StrayClosingBraceAtTopLevelDoesNotGoNegative)
{
    EXPECT_EQ("}\n", format_source("}\n"));
}

TEST(FormatterTest, StrayAccessSpecifierAtTopLevelStaysAtColumnZero)
{
    EXPECT_EQ("public:\nint x;\n", format_source("public:\nint x;\n"));
}

TEST(FormatterTest, Utf8TextIsPreserved)
{
    EXPECT_EQ(
        "int main() {\n"
        "    // комментарий\n"
        "    return 0;\n"
        "}\n",
        format_source("int main() {\n// комментарий\nreturn 0;\n}\n"));
}

TEST(FormatterTest, CrlfBlankLineBecomesEmpty)
{
    EXPECT_EQ("int a;\n\nint b;\n", format_source("int a;\r\n\r\nint b;\r\n"));
}

TEST(FormatterTest, CrlfMultilineStringContentIsPreserved)
{
    const std::string input =
        "int main() {\r\n"
        "const char* s = R\"(a\r\n"
        " b\r\n"
        ")\";\r\n"
        "return 0;\r\n"
        "}\r\n";
    const std::string expected =
        "int main() {\n"
        "    const char* s = R\"(a\n"
        " b\n"
        ")\";\n"
        "    return 0;\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, LargeInputIsFormattedConsistently)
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

TEST(FormatterTest, UnbalancedBracesDoNotThrow)
{
    EXPECT_NO_THROW(format_source("int main() {\nreturn 0;\n"));
}

TEST(FormatterTest, FormattingIsIdempotent)
{
    const std::string messy =
        "int main() {\n"
        "  if (x) {\n"
        "return 1;\n"
        "}\n"
        "}\n";

    const std::string once = format_source(messy);

    EXPECT_EQ(once, format_source(once));
}

TEST(FormatterTest, MultipleClosingBracesOnOneLineAreDedentedPerLevel)
{
    const std::string input =
        "void f() {\n"
        "if (x) {\n"
        "y();\n"
        "}}\n";
    const std::string expected =
        "void f() {\n"
        "    if (x) {\n"
        "        y();\n"
        "    }\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, MacroContinuationLinesArePreserved)
{
    const std::string input =
        "#define A(x) \\\n"
        "    x + 1\n"
        "int main() {\n"
        "return 0;\n"
        "}\n";
    const std::string expected =
        "#define A(x) \\\n"
        "    x + 1\n"
        "int main() {\n"
        "    return 0;\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, SwitchCaseLabelsAndBodiesAreIndented)
{
    const std::string input =
        "void f() {\n"
        "switch (x) {\n"
        "case 1:\n"
        "foo();\n"
        "break;\n"
        "default:\n"
        "bar();\n"
        "}\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    switch (x) {\n"
        "        case 1:\n"
        "            foo();\n"
        "            break;\n"
        "        default:\n"
        "            bar();\n"
        "    }\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, UnbracedIfElseBodiesAreIndented)
{
    const std::string input =
        "void f() {\n"
        "if (x)\n"
        "foo();\n"
        "else\n"
        "bar();\n"
        "}\n";
    const std::string expected =
        "void f() {\n"
        "    if (x)\n"
        "        foo();\n"
        "    else\n"
        "        bar();\n"
        "}\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, TernaryContinuationLinesAreIndented)
{
    const std::string input =
        "int x = condition\n"
        "? value\n"
        ": other;\n";
    const std::string expected =
        "int x = condition\n"
        "    ? value\n"
        "    : other;\n";

    EXPECT_EQ(expected, format_source(input));
}

TEST(FormatterTest, DeeplyNestedInputDoesNotOverflowStack)
{
    constexpr int DEPTH = 20000;

    std::string input = "int x = ";
    input += std::string(DEPTH, '(');
    input += "1";
    input += std::string(DEPTH, ')');
    input += ";\n";

    EXPECT_NO_THROW(format_source(input));
}

TEST(FormatterTest, LargeInputFormatsInReasonableTime)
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
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    EXPECT_LT(elapsed_ms, TIME_BUDGET_MS);
}
