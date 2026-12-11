#pragma once

#include <gtest/gtest.h>

#include <ostream>
#include <string>

#include "Formatter/Formatter.h"
#include "Settings/Settings.h"
#include "TestPrint.h"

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
