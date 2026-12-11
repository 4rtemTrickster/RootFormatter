#include <gtest/gtest.h>

#include "Formatter/FormatterTestSupport.h"

class FormatterBraceStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleTest, FormatsWithSettings)
{
    Formatter formatter(GetParam().settings);

    EXPECT_EQ(GetParam().expected, formatter.format(GetParam().input));
}

INSTANTIATE_TEST_SUITE_P(BraceStyle, FormatterBraceStyleTest, ::testing::Values
(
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
