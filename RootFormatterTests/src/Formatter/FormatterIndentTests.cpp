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
        R"(int main() {
  return 0;
}
)"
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
        R"(int main() {

return 0;
}
)"
    },
    FormatSettingsCase{
        "KeepPreprocessorKeepsOriginalIndent",
        Settings(IndentStyle::Keep, 4),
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
        "KeepDoesNotSplitClosingBraces",
        Settings(IndentStyle::Keep, 4),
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
        "KeepPlusAllmanUsesDefaultIndentAfterBraceMove",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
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
        "KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion",
        Settings(IndentStyle::Keep, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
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
        "KeepPlusAttachJoinKeepsIndentation",
        Settings(IndentStyle::Keep, 4, BraceStyle::Attach),
        "int main()\n{\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanReindentsMixedSourceIndent",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\n\t  if (x) {\n\t\ty();\n\t  }\n}\n",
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
        "KeepPreservesMacroContinuation",
        Settings(IndentStyle::Keep, 4),
        R"(#define A(x) \
    x + 1
)",
        R"(#define A(x) \
    x + 1
)"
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
    }
),
::testing::PrintToStringParamName());
