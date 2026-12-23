#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"

class FormatterCommentAndLiteralTest : public FormatterParamTest<FormatCase> {};

TEST_P(FormatterCommentAndLiteralTest, FormatsAsExpected)
{
    const auto& param = GetParam();
    expect_formatting(param.input, param.expected);
}

INSTANTIATE_TEST_SUITE_P(CommentAndLiteral, FormatterCommentAndLiteralTest, ::testing::Values
(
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
        test_case_name("CrlfMultilineStringContentIsPreserved"),
        "int main() {\r\nconst char* s = R\"(a\r\n b\r\n)\";\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\n    const char* s = R\"(a\r\n b\r\n)\";\r\n    return 0;\r\n}\r\n"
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
        test_case_name("TrailingLineCommentKeepsCodeIndent"),
        R"(void f() {
int x; // c
}
)",
        R"(void f() {
    int x; // c
}
)"
    }
),
::testing::PrintToStringParamName());
