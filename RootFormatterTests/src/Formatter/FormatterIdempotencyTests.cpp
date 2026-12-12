#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"
#include "TestPrint.h"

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
)"}
    , IdempotencyCase{test_case_name("SwitchCase"), R"(void f() {
switch (x) {
case 1:
foo();
}
}
)"}
    , IdempotencyCase{test_case_name("BraceStyleAllman"), R"(int main() {
if (x) {
y();
}
}
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman)}
    , IdempotencyCase{test_case_name("BraceStyleAttach"), R"(int main()
{
    if (x)
    {
        y();
    }
}
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach)}
    , IdempotencyCase{test_case_name("SingleLineAttach"), R"(int main() { return 0; }
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach)}
    , IdempotencyCase{test_case_name("SingleLineAllman"), R"(int main() { return 0; }
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman)}
    , IdempotencyCase{test_case_name("BothParametersAllmanAttach"), R"(if (a) { x(); } else { y(); }
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Attach)}
    , IdempotencyCase{test_case_name("BothParametersAttachAllman"), R"(if (a) { x(); } else { y(); }
)", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Allman)}
    , IdempotencyCase{test_case_name("TabsIndent"), R"(int main() {
if (x) {
y();
}
}
)", Settings(IndentStyle::Tabs, 2)}
    , IdempotencyCase{test_case_name("KeepIndent"), "int main() {\n\t  if (x) {\n \t y();\n  }\n}\n", Settings(IndentStyle::Keep, 4)}
    , IdempotencyCase{test_case_name("KeepWithAllman"), R"(int main() {
if (x) {
y();
}
}
)", Settings(IndentStyle::Keep, 4, BraceStyle::Allman)}
    , IdempotencyCase{test_case_name("NormalizeIndent"), R"(int main() {
  if (x) {
    y();
  }
}
)", Settings(IndentStyle::Normalize, 4)}
    , IdempotencyCase{test_case_name("NormalizeTabsIndent"), "int main() {\n\tif (x) {\n\t\ty();\n\t}\n}\n", Settings(IndentStyle::Normalize, 4)}
),
::testing::PrintToStringParamName());
