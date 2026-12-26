#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterIndentNamespaceTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentNamespaceTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(IndentNamespace, FormatterIndentNamespaceTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("NamespaceKeepPreservesOriginal"),
        make_active({.namespace_style = NamespaceStyle::Keep}),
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
        test_case_name("NamespaceKeepPreservesExistingIndent"),
        make_active({.namespace_style = NamespaceStyle::Keep}),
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
        make_active({.namespace_style = NamespaceStyle::Indent}),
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
        make_active({.namespace_style = NamespaceStyle::NoIndent}),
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
        make_active({.namespace_style = NamespaceStyle::NoIndent}),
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
        make_active({.namespace_style = NamespaceStyle::NoIndent}),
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
        make_active({.brace_style = BraceStyle::Allman, .namespace_style = NamespaceStyle::NoIndent}),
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
        make({.indent_style = IndentStyle::Normalize, .namespace_style = NamespaceStyle::NoIndent}),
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
        test_case_name("NamespaceKeepIndentsInsertedLines"),
        make_active({.brace_style = BraceStyle::Allman, .namespace_style = NamespaceStyle::Keep}),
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
        test_case_name("NamespaceKeepKeepDetectsIndentForInsertedLines"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman, .namespace_style = NamespaceStyle::Keep}),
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
        test_case_name("NamespaceKeepDetectsTabsForInsertedLines"),
        make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman, .namespace_style = NamespaceStyle::Keep}),
        "namespace ns {\n\tvoid f() {\n\t\tint x;\n\t}\n}\n",
        "namespace ns\n{\n\tvoid f()\n\t{\n\t\tint x;\n\t}\n}\n"
    }
),
::testing::PrintToStringParamName());
