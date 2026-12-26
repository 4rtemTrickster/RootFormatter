#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;

class FormatterIndentKeepTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentKeepTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(IndentKeep, FormatterIndentKeepTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("KeepPreservesMixedIndentation"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\n\t  \treturn 0;\n}\n",
        "int main() {\n\t  \treturn 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesNestedIndentation"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n",
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesTrailingWhitespace"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\n\treturn 0;   \n}\n",
        "int main() {\n\treturn 0;   \n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepBlankLinesKeepLineWhitespace"),
        make({.indent_style = IndentStyle::Keep, .blank_lines = {.remove_after_open_brace_in_code = false}}),
        "int main() {\n\t\nreturn 0;\n}\n",
        "int main() {\n\t\nreturn 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesWhitespaceOnlyLine"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\nreturn 0;\n   \n}\n",
        "int main() {\nreturn 0;\n   \n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesFileWithoutFinalNewline"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\nreturn 0;\n}",
        "int main() {\nreturn 0;\n}"
    },
    FormatSettingsCase{
        test_case_name("KeepPreprocessorKeepsOriginalIndent"),
        make({.indent_style = IndentStyle::Keep}),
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
    FormatSettingsCase{
        test_case_name("KeepDoesNotSplitClosingBraces"),
        make({.indent_style = IndentStyle::Keep}),
        R"(void f() {
if (x) {
y();
}}
)",
        R"(void f() {
if (x) {
y();
}}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesDefaultIndentAfterBraceMove"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman}),
        R"(int main() {
if (x) {
y();
}
}
)",
        R"(int main()
{
    if (x)
    {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion"),
        make({.indent_style = IndentStyle::Keep, .single_line_brace_style = BraceStyle::Attach}),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanKeepsIndentWhenNoBraceMove"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman}),
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n",
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesUserIndentSize"),
        make({.indent_style = IndentStyle::Keep, .indent_size = 2, .brace_style = BraceStyle::Allman}),
        R"(int main() {
if (x) {
y();
}
}
)",
        R"(int main()
{
  if (x)
  {
    y();
  }
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAttachJoinKeepsIndentation"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Attach}),
        "int main()\n{\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanReindentsMixedSourceIndent"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman}),
        "int main() {\n\t  if (x) {\n\t\ty();\n\t  }\n}\n",
        "int main()\n{\n\t\tif (x)\n\t\t{\n\t\t\t\ty();\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesDetectedTabs"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman}),
        "int main() {\n\tif (x) {\n\t\ty();\n\t}\n}\n",
        "int main()\n{\n\tif (x)\n\t{\n\t\ty();\n\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesDetectedSpacesSize"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman}),
        R"(int main() {
  if (x) {
    y();
  }
}
)",
        R"(int main()
{
  if (x)
  {
    y();
  }
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesMacroContinuation"),
        make({.indent_style = IndentStyle::Keep}),
        R"(#define A(x) \
    x + 1
)",
        R"(#define A(x) \
    x + 1
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesRawStringContent"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n",
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepWithCrlfPreservesLeadingIndent"),
        make({.indent_style = IndentStyle::Keep}),
        "int main() {\r\n\treturn 0;\r\n}\r\n",
        "int main() {\r\n\treturn 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("KeepWithMultilineCommentPreservesContent"),
        make({.indent_style = IndentStyle::Keep}),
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
    FormatSettingsCase{
        test_case_name("KeepWithBracePassesReindentsInsertedLines"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Attach, .single_line_brace_style = BraceStyle::Attach}),
        R"(int main() {
  int a = 1;
if (a)
{
}
else
{
}
void g() { x(); }
}
)",
        R"(int main() {
  int a = 1;
  if (a) {
  } else {
  }
  void g() {
    x();
  }
}
)"
    }
),
::testing::PrintToStringParamName());
