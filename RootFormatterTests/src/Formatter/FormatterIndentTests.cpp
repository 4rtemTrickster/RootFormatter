#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"

class FormatterIndentSettingsTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentSettingsTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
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
        "int main()\n{\n\t\tif (x)\n\t\t{\n\t\t\t\ty();\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanUsesDetectedTabs",
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\n\tif (x) {\n\t\ty();\n\t}\n}\n",
        "int main()\n{\n\tif (x)\n\t{\n\t\ty();\n\t}\n}\n"
    },
    FormatSettingsCase{
        "KeepPlusAllmanUsesDetectedSpacesSize",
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
        "NormalizeUsesSpacesAndDetectedSize",
        Settings(IndentStyle::Normalize, 8),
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
        "NormalizeUsesTabs",
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    },
    FormatSettingsCase{
        "NormalizeUsesDetectedSizeForTabs",
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n",
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        "NormalizeMajorityWinsOverTabs",
        Settings(IndentStyle::Normalize, 8),
        "int main() {\n\tif (a) {\n  b();\n  c();\n  }\n}\n",
        R"(int main() {
  if (a) {
    b();
    c();
  }
}
)"
    },
    FormatSettingsCase{
        "NormalizeFallsBackToConfiguredSizeWithoutIndent",
        Settings(IndentStyle::Normalize, 2),
        R"(int main() {
return 0;
}
)",
        R"(int main() {
  return 0;
}
)"
    },
    FormatSettingsCase{
        "NormalizeHandlesAlignedContinuation",
        Settings(IndentStyle::Normalize, 4),
        R"(int main() {
    foo(a,
         b);
}
)",
        R"(int main() {
    foo(a,
        b);
}
)"
    },
    FormatSettingsCase{
        "NormalizeClampsTooLargeSize",
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n" + std::string(20, ' ') + "return 0;\n}\n",
        "int main() {\n" + std::string(16, ' ') + "return 0;\n}\n"
    },
    FormatSettingsCase{
        "NormalizeTieFallsBackToConfigured",
        Settings(IndentStyle::Normalize, 2),
        "int main() {\n\tif (a) {\n  b();\n\t}\n  }\n",
        "int main() {\n  if (a) {\n    b();\n  }\n}\n"
    },
    FormatSettingsCase{
        "NormalizeWithCrlf",
        Settings(IndentStyle::Normalize, 4),
        "int main() {\r\n  return 0;\r\n}\r\n",
        "int main() {\r\n  return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        "NormalizeIgnoresBlockCommentContinuation",
        Settings(IndentStyle::Normalize, 4),
        R"(/**
 * doc
 */
int main() {
    if (x) {
        y();
    }
}
)",
        R"(/**
 * doc
 */
int main() {
    if (x) {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        "NormalizeIsOrderIndependent",
        Settings(IndentStyle::Normalize, 4),
        R"(int main() {
            if (x) {
        y();
    }
}
)",
        R"(int main() {
    if (x) {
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
        "int main() {\r\n\treturn 0;\r\n}\r\n"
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
    },
    FormatSettingsCase{
        "KeepWithBracePassesReindentsInsertedLines",
        Settings(IndentStyle::Keep, 4, BraceStyle::Attach, BraceStyle::Attach),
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
    },
    FormatSettingsCase{
        "NormalizeIgnoresMixedIndentation",
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n \treturn 0;\n}\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        "NormalizeStepTieBreakPrefersSmallerStep",
        Settings(IndentStyle::Normalize, 4),
        R"(int main() {
  if (x) {
      y();
  }
}
)",
        R"(int main() {
  if (x) {
    y();
  }
}
)"
    },
    FormatSettingsCase{
        "NormalizeSkipsPointerDereferenceLines",
        Settings(IndentStyle::Normalize, 8),
        R"(void f() {
    *ptr = x;
}
)",
        R"(void f() {
        *ptr = x;
}
)"
    },
    FormatSettingsCase{
        "NamespaceLeavePreservesOriginal",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
        R"(namespace ns {
int x;
}
)",
        R"(namespace ns {
int x;
}
)"
    },
    FormatSettingsCase{
        "NamespaceLeavePreservesExistingIndent",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
        R"(namespace ns {
    int x;
}
)",
        R"(namespace ns {
    int x;
}
)"
    },
    FormatSettingsCase{
        "NamespaceIndentForcesContent",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Indent),
        R"(namespace ns {
int x;
}
)",
        R"(namespace ns {
    int x;
}
)"
    },
    FormatSettingsCase{
        "NamespaceNoIndentDoesNotIndentContent",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
        R"(namespace ns {
int x;
}
)",
        R"(namespace ns {
int x;
}
)"
    },
    FormatSettingsCase{
        "NamespaceNoIndentNestedNamespaces",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
        R"(namespace a {
namespace b {
int x;
}
}
)",
        R"(namespace a {
namespace b {
int x;
}
}
)"
    },
    FormatSettingsCase{
        "NamespaceNoIndentWithFunctionBodyStillIndented",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
        R"(namespace ns {
void f() {
int x;
}
}
)",
        R"(namespace ns {
void f() {
    int x;
}
}
)"
    },
    FormatSettingsCase{
        "NamespaceNoIndentWithAllman",
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
        R"(namespace ns
{
int x;
}
)",
        R"(namespace ns
{
int x;
}
)"
    }
),
::testing::PrintToStringParamName());
