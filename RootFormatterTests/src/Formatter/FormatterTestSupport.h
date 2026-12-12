#pragma once

#include <gtest/gtest.h>

#include <ostream>
#include <string>

#include "Formatter/Formatter.h"
#include "Settings/Settings.h"
#include "TestPrint.h"

/// Убирает все пробельные символы: форматтер не имеет права менять остальное.
inline std::string strip_whitespace(const std::string& text)
{
    std::string result;
    result.reserve(text.size());

    for (const char ch : text)
    {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
        {
            result.push_back(ch);
        }
    }

    return result;
}

/// База тестов форматтера: добавляет общий хелпер format_source к любому базовому классу gtest.
template <typename Base>
class FormatterTestSupport : public Base
{
protected:
    std::string format_source(const std::string& source)
    {
        Formatter formatter;
        return formatter.format(source);
    }

    /// Точный результат плюс два инварианта форматтера: непробельные символы
    /// сохраняются, а ожидаемый текст является неподвижной точкой.
    void expect_formatting(const std::string& input, const std::string& expected)
    {
        const std::string actual = format_source(input);

        EXPECT_EQ(expected, actual);
        EXPECT_EQ(strip_whitespace(input), strip_whitespace(actual));
        EXPECT_EQ(expected, format_source(expected));
    }

    void expect_formatting(const Settings& settings, const std::string& input, const std::string& expected)
    {
        Formatter formatter(settings);
        const std::string actual = formatter.format(input);

        EXPECT_EQ(expected, actual);
        EXPECT_EQ(strip_whitespace(input), strip_whitespace(actual));
        EXPECT_EQ(expected, formatter.format(expected));
    }
};

/// База для непараметризованных тестов форматтера.
using FormatterTestBase = FormatterTestSupport<::testing::Test>;

/// База для параметризованных тестов форматтера.
template <typename Param>
using FormatterParamTest = FormatterTestSupport<::testing::TestWithParam<Param>>;

/// Параметр: исходник и ожидаемый результат его форматирования.
struct FormatCase
{
    test_case_name name;
    std::string input;
    std::string expected;
};

inline std::ostream& operator << (std::ostream& stream, const FormatCase& test_case)
{
    return stream << test_case.name;
}

/// Параметр: настройки, исходник и ожидаемый результат форматирования.
struct FormatSettingsCase
{
    test_case_name name;
    Settings settings;
    std::string input;
    std::string expected;
};

inline std::ostream& operator << (std::ostream& stream, const FormatSettingsCase& test_case)
{
    return stream << test_case.name;
}
