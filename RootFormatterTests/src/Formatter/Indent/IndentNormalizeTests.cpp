#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;

class FormatterIndentNormalizeTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentNormalizeTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(IndentNormalize, FormatterIndentNormalizeTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("NormalizeUsesSpacesAndDetectedSize"),
        make({.indent_style = IndentStyle::Normalize, .indent_size = 8}),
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
        make({.indent_style = IndentStyle::Normalize}),
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeUsesDetectedSizeForTabs"),
        make({.indent_style = IndentStyle::Normalize}),
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n",
        "int main() {\n\t\tif (x) {\n\t\t\t\treturn 0;\n\t\t}\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeMajorityWinsOverTabs"),
        make({.indent_style = IndentStyle::Normalize, .indent_size = 8}),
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
        make({.indent_style = IndentStyle::Normalize, .indent_size = 2}),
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
        make({.indent_style = IndentStyle::Normalize}),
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
        make({.indent_style = IndentStyle::Normalize}),
        "int main() {\n" + std::string(20, ' ') + "return 0;\n}\n",
        "int main() {\n" + std::string(16, ' ') + "return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeTieFallsBackToConfigured"),
        make({.indent_style = IndentStyle::Normalize, .indent_size = 2}),
        "int main() {\n\tif (a) {\n  b();\n\t}\n  }\n",
        "int main() {\n  if (a) {\n    b();\n  }\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeWithCrlf"),
        make({.indent_style = IndentStyle::Normalize}),
        "int main() {\r\n  return 0;\r\n}\r\n",
        "int main() {\r\n  return 0;\r\n}\r\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeIgnoresBlockCommentContinuation"),
        make({.indent_style = IndentStyle::Normalize}),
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
        make({.indent_style = IndentStyle::Normalize}),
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
        test_case_name("NormalizeIgnoresMixedIndentation"),
        make({.indent_style = IndentStyle::Normalize}),
        "int main() {\n \treturn 0;\n}\n",
        "int main() {\n    return 0;\n}\n"
    },
    FormatSettingsCase{
        test_case_name("NormalizeStepTieBreakPrefersSmallerStep"),
        make({.indent_style = IndentStyle::Normalize}),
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
        make({.indent_style = IndentStyle::Normalize, .indent_size = 8}),
        R"(void f() {
    *ptr = x;
}
)",
        R"(void f() {
        *ptr = x;
}
)"
    }
),
::testing::PrintToStringParamName());
