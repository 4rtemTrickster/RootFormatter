#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterIndentStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterIndentStyleTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(IndentStyle, FormatterIndentStyleTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("SpacesSizeTwo"),
        make_active({.indent_size = 2}),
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
        make_active({.indent_size = 3}),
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
        make({.indent_style = IndentStyle::Tabs, .indent_size = 2}),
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
        make({.indent_style = IndentStyle::Tabs}),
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
        make({.indent_style = IndentStyle::Tabs, .indent_size = 1}),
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
        make_active({.indent_size = 2}),
        "int main() {\n \t return 0;\n}\n",
        R"(int main() {
  return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("MixedLeadingWhitespaceIsNormalizedToTabs"),
        make({.indent_style = IndentStyle::Tabs, .indent_size = 2}),
        "int main() {\n \t return 0;\n}\n",
        "int main() {\n\t\treturn 0;\n}\n"
    }
),
::testing::PrintToStringParamName());
