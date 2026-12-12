#include <gtest/gtest.h>

#include <string>

#include "Formatter/FormatterTestSupport.h"
#include "TestPrint.h"

struct MalformedInputCase
{
    test_case_name name;
    std::string input;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(MalformedInputCase)

class FormatterMalformedInputTest : public FormatterParamTest<MalformedInputCase> {};

TEST_P(FormatterMalformedInputTest, DoesNotThrow)
{
    EXPECT_NO_THROW(format_source(GetParam().input));
}

INSTANTIATE_TEST_SUITE_P(Malformed, FormatterMalformedInputTest, ::testing::Values
(
      MalformedInputCase{"MissingClosingBrace", R"(int main() {
return 0;
)"}
    , MalformedInputCase{"MissingInitializer", R"(int x = ;
)"}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterDeepNestingTest : public FormatterTestBase {};

TEST_F(FormatterDeepNestingTest, DeeplyNestedInputDoesNotOverflowStack)
{
    constexpr int DEPTH = 20000;

    std::string input = "int x = ";
    input += std::string(DEPTH, '(');
    input += "1";
    input += std::string(DEPTH, ')');
    input += ";\n";

    EXPECT_NO_THROW(format_source(input));
}
