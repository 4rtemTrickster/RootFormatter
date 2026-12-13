#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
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
    EXPECT_NO_THROW
    ({
        const std::string formatted = format_source(GetParam().input);
        EXPECT_EQ(strip_whitespace(GetParam().input), strip_whitespace(formatted));
    });
}

INSTANTIATE_TEST_SUITE_P(Malformed, FormatterMalformedInputTest, ::testing::Values
(
      MalformedInputCase{test_case_name("MissingClosingBrace"), R"(int main() {
return 0;
)"}
    , MalformedInputCase{test_case_name("MissingInitializer"), R"(int x = ;
)"}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormatterUnterminatedLiteralTest : public FormatterTestBase {};

TEST_F(FormatterUnterminatedLiteralTest, UnterminatedRawStringIsNotCompleted)
{
    const std::string input = "const char* s = R\"(abc";
    const std::string formatted = format_source(input);

    // Перевод строки не дописывается внутрь незакрытого литерала.
    EXPECT_EQ(formatted.find("abc\n"), std::string::npos);
    ASSERT_FALSE(formatted.empty());
    EXPECT_EQ(formatted.back(), 'c');
}

class FormatterDeepNestingTest : public FormatterTestBase {};

TEST_F(FormatterDeepNestingTest, DeeplyNestedInputDoesNotOverflowStack)
{
    constexpr int DEPTH = 20000;

    std::string input = "int x = ";
    input += std::string(DEPTH, '(');
    input += "1";
    input += std::string(DEPTH, ')');
    input += ";\n";

    EXPECT_NO_THROW
    ({
        const std::string formatted = format_source(input);
        EXPECT_EQ(strip_whitespace(input), strip_whitespace(formatted));
    });
}

TEST_F(FormatterDeepNestingTest, DeeplyNestedBracesStayFastAndBounded)
{
    constexpr int DEPTH = 500;
    constexpr long long TIME_BUDGET_MS = 5000;

    // Уровень отступа ограничен Formatter::MAX_INDENT_LEVELS (100), поэтому
    // строка не может быть длиннее предела отступа плюс небольшой хвост.
    constexpr std::size_t MAX_EXPECTED_LINE_LENGTH = 100 * Settings::DEFAULT_INDENT_SIZE + 8;

    std::string input;
    for (int i = 0; i < DEPTH; ++i)
    {
        input += "{\n";
    }
    input += "int x;\n";
    for (int i = 0; i < DEPTH; ++i)
    {
        input += "}\n";
    }

    std::string formatted;
    const auto start = std::chrono::steady_clock::now();
    EXPECT_NO_THROW(formatted = format_source(input));
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    EXPECT_LT(elapsed_ms, TIME_BUDGET_MS);
    EXPECT_EQ(strip_whitespace(input), strip_whitespace(formatted));

    std::size_t max_line_length = 0;
    std::size_t line_start = 0;
    while (line_start < formatted.size())
    {
        const std::size_t line_end = formatted.find('\n', line_start);
        const std::size_t content_end = (line_end == std::string::npos) ? formatted.size() : line_end;

        max_line_length = std::max(max_line_length, content_end - line_start);

        if (line_end == std::string::npos)
        {
            break;
        }

        line_start = line_end + 1;
    }

    EXPECT_LE(max_line_length, MAX_EXPECTED_LINE_LENGTH);
}
