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
        test_case_name("SpacesSizeTwo"),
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
        test_case_name("SpacesSizeThree"),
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
        test_case_name("TabsSizeTwo"),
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
        test_case_name("TabsSizeFour"),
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
        test_case_name("TabsSizeOne"),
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
        test_case_name("MixedLeadingWhitespaceIsNormalizedToSpaces"),
        Settings(IndentStyle::Spaces, 2),
        "int main() {\n \t return 0;\n}\n",
        R"(int main() {
  return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("MixedLeadingWhitespaceIsNormalizedToTabs"),
        Settings(IndentStyle::Tabs, 2),
        "int main() {\n \t return 0;\n}\n",
        "int main() {\n\t\treturn 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesMixedIndentation"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\t  \treturn 0;\n}\n",
        "int main() {\n\t  \treturn 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesNestedIndentation"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n",
        "int main() {\n\tif (x) {\n  return 0;\n }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepTrimsTrailingWhitespace"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\treturn 0;   \n}\n",
        "int main() {\n\treturn 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepBlankLinesStayEmpty"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\t\nreturn 0;\n}\n",
        R"(int main() {

return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPreprocessorKeepsOriginalIndent"),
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
        test_case_name("KeepDoesNotSplitClosingBraces"),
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
        test_case_name("KeepPlusAllmanUsesDefaultIndentAfterBraceMove"),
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
        test_case_name("KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Leave, BraceStyle::Attach),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanKeepsIndentWhenNoBraceMove"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n",
        "int main()\n{\n\t  if (x)\n\t  {\n\t  y();\n\t  }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesUserIndentSize"),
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
        test_case_name("KeepPlusAttachJoinKeepsIndentation"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Attach),
        "int main()\n{\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanReindentsMixedSourceIndent"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\n\t  if (x) {\n\t\ty();\n\t  }\n}\n",
        "int main()\n{\n\t\tif (x)\n\t\t{\n\t\t\t\ty();\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesDetectedTabs"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman),
        "int main() {\n\tif (x) {\n\t\ty();\n\t}\n}\n",
        "int main()\n{\n\tif (x)\n\t{\n\t\ty();\n\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepPlusAllmanUsesDetectedSpacesSize"),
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
        test_case_name("NormalizeUsesSpacesAndDetectedSize"),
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
        test_case_name("NormalizeUsesTabs"),
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeUsesDetectedSizeForTabs"),
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n",
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeMajorityWinsOverTabs"),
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
        test_case_name("NormalizeFallsBackToConfiguredSizeWithoutIndent"),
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
        test_case_name("NormalizeHandlesAlignedContinuation"),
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
        test_case_name("NormalizeClampsTooLargeSize"),
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n" + std::string(20, ' ') + "return 0;\n}\n",
        "int main() {\n" + std::string(16, ' ') + "return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeTieFallsBackToConfigured"),
        Settings(IndentStyle::Normalize, 2),
        "int main() {\n\tif (a) {\n  b();\n\t}\n  }\n",
        "int main() {\n  if (a) {\n    b();\n  }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeWithCrlf"),
        Settings(IndentStyle::Normalize, 4),
        "int main() {\r\n  return 0;\r\n}\r\n",
        "int main() {\r\n  return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeIgnoresBlockCommentContinuation"),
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
        test_case_name("NormalizeIsOrderIndependent"),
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
        test_case_name("KeepPreservesMacroContinuation"),
        Settings(IndentStyle::Keep, 4),
        R"(#define A(x) \
    x + 1
)",
        R"(#define A(x) \
    x + 1
)"
    },
    FormatSettingsCase{
        test_case_name("KeepPreservesRawStringContent"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n",
        "int main() {\n\tconst char* s = R\"(a\n b\n)\";\n}\n"
    },
    FormatSettingsCase{
        test_case_name("KeepWithCrlfPreservesLeadingIndent"),
        Settings(IndentStyle::Keep, 4),
        "int main() {\r\n\treturn 0;\r\n}\r\n",
        "int main() {\r\n\treturn 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("KeepWithMultilineCommentPreservesContent"),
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
        test_case_name("KeepWithBracePassesReindentsInsertedLines"),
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
        test_case_name("NormalizeIgnoresMixedIndentation"),
        Settings(IndentStyle::Normalize, 4),
        "int main() {\n \treturn 0;\n}\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeStepTieBreakPrefersSmallerStep"),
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
        test_case_name("NormalizeSkipsPointerDereferenceLines"),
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
        test_case_name("NamespaceLeavePreservesOriginal"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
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
        test_case_name("NamespaceLeavePreservesExistingIndent"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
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
        test_case_name("NamespaceIndentForcesContent"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Indent),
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
        test_case_name("NamespaceNoIndentDoesNotIndentContent"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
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
        test_case_name("NamespaceNoIndentNestedNamespaces"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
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
        test_case_name("NamespaceNoIndentWithFunctionBodyStillIndented"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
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
        test_case_name("NamespaceNoIndentWithAllman"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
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
    },
    FormatSettingsCase{
        test_case_name("NormalizeKeepsNamespaceNoIndent"),
        Settings(IndentStyle::Normalize, 4, BraceStyle::Leave, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::NoIndent),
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
        test_case_name("NamespaceLeaveIndentsInsertedLines"),
        Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
        R"(namespace ns {
    void f() {
        int x;
    }
}
)",
        R"(namespace ns
{
    void f()
    {
        int x;
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("NamespaceLeaveKeepDetectsIndentForInsertedLines"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
        R"(namespace ns {
  void f() {
    int x;
  }
}
)",
        R"(namespace ns
{
  void f()
  {
    int x;
  }
}
)"
    },
    FormatSettingsCase{
        test_case_name("NamespaceLeaveDetectsTabsForInsertedLines"),
        Settings(IndentStyle::Keep, 4, BraceStyle::Allman, BraceStyle::Leave, LineEndingStyle::Keep, std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, NamespaceStyle::Leave),
        "namespace ns {\n\tvoid f() {\n\t\tint x;\n\t}\n}\n",
        "namespace ns\n{\n\tvoid f()\n\t{\n\t\tint x;\n\t}\n}\n"
    }
),
::testing::PrintToStringParamName());
