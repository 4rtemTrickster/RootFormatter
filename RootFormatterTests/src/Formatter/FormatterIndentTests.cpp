#include <gtest/gtest.h>

#include "Formatter/FormatterTestSupport.h"

class FormatterIndentSettingsTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentSettingsTest, FormatsWithSettings)
{
    Formatter formatter(GetParam().settings);

    EXPECT_EQ(GetParam().expected, formatter.format(GetParam().input));
}

INSTANTIATE_TEST_SUITE_P(IndentStyle, FormatterIndentSettingsTest, ::testing::Values
(
    FormatSettingsCase{
        "SpacesSizeTwo",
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
        "SpacesSizeThree",
        Settings(IndentStyle::Spaces, 3),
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
        "TabsSizeTwo",
        Settings(IndentStyle::Tabs, 2),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        "TabsSizeFour",
        Settings(IndentStyle::Tabs, 4),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        "int main() {\n\t\t\t\tif (x) {\n\t\t\t\t\t\t\t\treturn 0;\n\t\t\t\t}\n}\n"
    },
    FormatSettingsCase{
        "TabsSizeOne",
        Settings(IndentStyle::Tabs, 1),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    },
    FormatSettingsCase{
        "MixedLeadingWhitespaceIsNormalizedToSpaces",
        Settings(IndentStyle::Spaces, 2),
        "int main() {\n \t return 0;\n}\n",
        "int main() {\n  return 0;\n}\n"
    },
    FormatSettingsCase{
        "MixedLeadingWhitespaceIsNormalizedToTabs",
        Settings(IndentStyle::Tabs, 2),
        "int main() {\n \t return 0;\n}\n",
        "int main() {\n\t\treturn 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPreservesMixedIndentation",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\t  \treturn 0;\n}\n",
        "int main() {\n\t  \treturn 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPreservesNestedIndentation",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n",
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n"
    },
    FormatSettingsCase{
        "KeepTrimsTrailingWhitespace",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\treturn 0;   \n}\n",
        "int main() {\n\treturn 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepBlankLinesStayEmpty",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\t\nreturn 0;\n}\n",
        "int main() {\n\nreturn 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPreprocessorKeepsOriginalIndent",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n  #ifdef _WIN32\nreturn 0;\n  #endif\n}\n",
        "int main() {\n  #ifdef _WIN32\nreturn 0;\n  #endif\n}\n"
    },
    FormatSettingsCase{
        "KeepDoesNotSplitClosingBraces",
        Settings(IndentStyle::Keep, 4),
        "void f() {\nif (x) {\ny();\n}}\n",
        "void f() {\nif (x) {\ny();\n}}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanUsesDefaultIndentAfterBraceMove",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\nif (x) {\ny();\n}\n}\n",
        "int main()\n{\n    if (x)\n    {\n        y();\n    }\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion",
        Settings(IndentStyle::Keep, 4, BraceStyle::Leave, BraceStyle::Attach),
        "int main() { return 0; }\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanKeepsIndentWhenNoBraceMove",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n",
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanUsesUserIndentSize",
        Settings(IndentStyle::Keep, 2, BraceStyle::Allman),
        "int main() {\nif (x) {\ny();\n}\n}\n",
        "int main()\n{\n  if (x)\n  {\n    y();\n  }\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAttachJoinKeepsIndentation",
        Settings(IndentStyle::Keep, 4, BraceStyle::Attach),
        "int main()\n{\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanReindentsMixedSourceIndent",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\n\t  if (x) {\n\t\ty();\n\t  }\n}\n",
        "int main()\n{\n    if (x)\n    {\n        y();\n    }\n}\n"
    },
    FormatSettingsCase{
        "KeepPreservesMacroContinuation",
        Settings(IndentStyle::Keep, 4),
        "#define A(x) \\\n    x + 1\n",
        "#define A(x) \\\n    x + 1\n"
    },
    FormatSettingsCase{
        "KeepPreservesRawStringContent",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n",
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n"
    },
    FormatSettingsCase{
        "KeepWithCrlfPreservesLeadingIndent",
        Settings(IndentStyle::Keep, 4),
        "int main() {\r\n\treturn 0;\r\n}\r\n",
        "int main() {\n\treturn 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepWithMultilineCommentPreservesContent",
        Settings(IndentStyle::Keep, 4),
        "int main() {\n/* a\n  b */\nreturn 0;\n}\n",
        "int main() {\n/* a\n  b */\nreturn 0;\n}\n"
    }
),
::testing::PrintToStringParamName());
