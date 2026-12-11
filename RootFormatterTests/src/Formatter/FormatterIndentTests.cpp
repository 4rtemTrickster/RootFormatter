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
        "IndentWidthIsRespected",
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
        "TabIndentStyleUsesTabs",
        Settings(IndentStyle::Tabs, 4),
        R"(int main() {
if (x) {
return 0;
}
}
)",
        "int main() {\n\tif (x) {\n\t\treturn 0;\n\t}\n}\n"
    }
),
::testing::PrintToStringParamName());
