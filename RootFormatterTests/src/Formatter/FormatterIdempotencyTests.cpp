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
      IdempotencyCase{"NestedIfBlocks", R"(int main() {
  if (x) {
return 1;
}
}
)"}
    , IdempotencyCase{"SwitchCase", R"(void f() {
switch (x) {
case 1:
foo();
}
}
)"}
    , IdempotencyCase{"BraceStyleAllman", "int main() {\nif (x) {\ny();\n}\n}\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman)}
    , IdempotencyCase{"BraceStyleAttach", "int main()\n{\n    if (x)\n    {\n        y();\n    }\n}\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach)}
    , IdempotencyCase{"SingleLineAttach", "int main() { return 0; }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Attach)}
    , IdempotencyCase{"SingleLineAllman", "int main() { return 0; }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Leave, BraceStyle::Allman)}
    , IdempotencyCase{"BothParametersAllmanAttach", "if (a) { x(); } else { y(); }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Allman, BraceStyle::Attach)}
    , IdempotencyCase{"BothParametersAttachAllman", "if (a) { x(); } else { y(); }\n", Settings(IndentStyle::Spaces, 4, BraceStyle::Attach, BraceStyle::Allman)}
    , IdempotencyCase{"TabsIndent", "int main() {\nif (x) {\ny();\n}\n}\n", Settings(IndentStyle::Tabs, 2)}
    , IdempotencyCase{"KeepIndent", "int main() {\n\t  if (x) {\n \t y();\n  }\n}\n", Settings(IndentStyle::Keep, 4)}
    , IdempotencyCase{"KeepWithAllman", "int main() {\nif (x) {\ny();\n}\n}\n", Settings(IndentStyle::Keep, 4, BraceStyle::Allman)}
),
::testing::PrintToStringParamName());
