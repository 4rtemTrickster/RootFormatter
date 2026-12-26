#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

struct IdempotencyCase
{
    test_case_name name;
    std::string input;
    Settings settings;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(IdempotencyCase)

class FormatterIdempotencyTest : public FormatterParamTest<IdempotencyCase> {};

TEST_P(FormatterIdempotencyTest, SecondPassIsUnchanged)
{
    Formatter formatter(GetParam().settings);

    const std::string once = formatter.format(GetParam().input);

    EXPECT_EQ(once, formatter.format(once));
}

INSTANTIATE_TEST_SUITE_P(Inputs, FormatterIdempotencyTest, ::testing::Values
(
      IdempotencyCase{test_case_name("NestedIfBlocks"), R"(int main() {
  if (x) {
return 1;
}
}
)", make_active()}
    , IdempotencyCase{test_case_name("SwitchCase"), R"(void f() {
switch (x) {
case 1:
foo();
}
}
)", make_active()}
    , IdempotencyCase{test_case_name("BraceStyleAllman"), R"(int main() {
if (x) {
y();
}
}
)", make({.brace_style = BraceStyle::Allman})}
    , IdempotencyCase{test_case_name("BraceStyleAttach"), R"(int main()
{
    if (x)
    {
        y();
    }
}
)", make({.brace_style = BraceStyle::Attach})}
    , IdempotencyCase{test_case_name("SingleLineAttach"), R"(int main() { return 0; }
)", make({.single_line_brace_style = BraceStyle::Attach})}
    , IdempotencyCase{test_case_name("SingleLineAllman"), R"(int main() { return 0; }
)", make({.single_line_brace_style = BraceStyle::Allman})}
    , IdempotencyCase{test_case_name("BothParametersAllmanAttach"), R"(if (a) { x(); } else { y(); }
)", make({.brace_style = BraceStyle::Allman, .single_line_brace_style = BraceStyle::Attach})}
    , IdempotencyCase{test_case_name("BothParametersAttachAllman"), R"(if (a) { x(); } else { y(); }
)", make({.brace_style = BraceStyle::Attach, .single_line_brace_style = BraceStyle::Allman})}
    , IdempotencyCase{test_case_name("TabsIndent"), R"(int main() {
if (x) {
y();
}
}
)", make({.indent_style = IndentStyle::Tabs, .indent_size = 2})}
    , IdempotencyCase{test_case_name("KeepIndent"), "int main() {\n\t  if (x) {\n \t y();\n  }\n}\n", make({.indent_style = IndentStyle::Keep})}
    , IdempotencyCase{test_case_name("KeepWithAllman"), R"(int main() {
if (x) {
y();
}
}
)", make({.indent_style = IndentStyle::Keep, .brace_style = BraceStyle::Allman})}
    , IdempotencyCase{test_case_name("NormalizeIndent"), R"(int main() {
  if (x) {
    y();
  }
}
)", make({.indent_style = IndentStyle::Normalize})}
    , IdempotencyCase{test_case_name("NormalizeTabsIndent"), "int main() {\n\tif (x) {\n\t\ty();\n\t}\n}\n", make({.indent_style = IndentStyle::Normalize})}
    , IdempotencyCase{test_case_name("BeforeAnglesRemoved"), R"(std::map <std::vector <int>, int> m;
)", make({.after_comma = true, .before_angle_brackets = false})}
    , IdempotencyCase{test_case_name("BeforeAnglesAdded"), R"(template<typename T> struct A;
)", make({.before_angle_brackets = true})}
),
::testing::PrintToStringParamName());
